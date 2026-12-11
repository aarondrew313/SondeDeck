#include "sx1262_receiver.h"

#include <SPI.h>

#include "../config/board_pins.h"
#include "sx126x_long_rx.h"

extern "C" {
#include <sx126x.h>
#include <sx126x_hal.h>
#include <sx126x_regs.h>
}

namespace {
constexpr size_t FRAME_BYTES = RadioConfig::CAPTURED_FRAME_BYTES;

Sx126xLongRxState longRx = {};

bool report(const char* operation, sx126x_status_t status) {
    if (status == SX126X_STATUS_OK) {
        Serial.printf("%-32s OK\n", operation);
        return true;
    }
    Serial.printf("%-32s FAILED (%d)\n", operation, static_cast<int>(status));
    return false;
}

// SetDIO2AsRfSwitchCtrl has no wrapper in the Semtech driver.
sx126x_status_t enableDio2RfSwitch() {
    const uint8_t command = 0x9D;
    const uint8_t enabled = 0x01;
    return sx126x_hal_write(nullptr, &command, 1, &enabled, 1) == SX126X_HAL_STATUS_OK
        ? SX126X_STATUS_OK
        : SX126X_STATUS_ERROR;
}

sx126x_status_t enableBoostedRxGain() {
    uint8_t gain = 0x96;
    return sx126x_write_register(nullptr, SX126X_REG_RXGAIN, &gain, 1);
}
}

bool Sx1262Receiver::begin() {
    pinMode(BoardPins::POWER_ENABLE, OUTPUT);
    digitalWrite(BoardPins::POWER_ENABLE, HIGH);
    delay(100);

    // Deselect every device on the shared SPI bus before talking to any.
    for (int pin : {BoardPins::DISPLAY_CS, BoardPins::SD_CS, BoardPins::RADIO_NSS, BoardPins::RADIO_RESET}) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, HIGH);
    }
    pinMode(BoardPins::RADIO_BUSY, INPUT);
    pinMode(BoardPins::RADIO_DIO1, INPUT);

    SPI.begin(BoardPins::SPI_SCK, BoardPins::SPI_MISO, BoardPins::SPI_MOSI, BoardPins::RADIO_NSS);

    return configureRadio() && startSearching();
}

bool Sx1262Receiver::configureRadio() {
    Serial.println("Configuring SX1262 for RS41...");

    if (!report("Reset", sx126x_reset(nullptr)) ||
        !report("TCXO 1.6 V", sx126x_set_dio3_as_tcxo_ctrl(nullptr, SX126X_TCXO_CTRL_1_6V, 128))) {
        return false;
    }
    delay(3);

    sx126x_mod_params_gfsk_t modulation = {};
    modulation.br_in_bps = RadioConfig::BIT_RATE_BPS;
    modulation.fdev_in_hz = RadioConfig::FDEV_HZ;
    modulation.pulse_shape = SX126X_GFSK_PULSE_SHAPE_OFF;
    modulation.bw_dsb_param = SX126X_GFSK_BW_39000;

    // No preamble or CRC matching: the RS41 sync word marks the frame start
    // and the decoder does its own error correction.
    sx126x_pkt_params_gfsk_t packet = {};
    packet.preamble_len_in_bits = 0;
    packet.preamble_detector = SX126X_GFSK_PREAMBLE_DETECTOR_MIN_24BITS;
    packet.sync_word_len_in_bits = 64;
    packet.address_filtering = SX126X_GFSK_ADDRESS_FILTERING_DISABLE;
    packet.header_type = SX126X_GFSK_PKT_FIX_LEN;
    packet.pld_len_in_bytes = 255;
    packet.crc_type = SX126X_GFSK_CRC_OFF;
    packet.dc_free = SX126X_GFSK_DC_FREE_OFF;

    return report("Standby RC", sx126x_set_standby(nullptr, SX126X_STANDBY_CFG_RC)) &&
           report("DC-DC regulator", sx126x_set_reg_mode(nullptr, SX126X_REG_MODE_DCDC)) &&
           report("DIO2 RF switch", enableDio2RfSwitch()) &&
           report("Packet type GFSK", sx126x_set_pkt_type(nullptr, SX126X_PKT_TYPE_GFSK)) &&
           report("RF frequency", sx126x_set_rf_freq(nullptr, frequencyHz_)) &&
           report("GFSK modulation", sx126x_set_gfsk_mod_params(nullptr, &modulation)) &&
           report("Long packet parameters", sx126xLongRxConfigure(nullptr, &packet)) &&
           report("RS41 sync word", sx126x_set_gfsk_sync_word(nullptr, RadioConfig::SYNC_WORD,
                                                               sizeof(RadioConfig::SYNC_WORD))) &&
           report("DIO1 sync interrupt",
                  sx126x_set_dio_irq_params(nullptr, SX126X_IRQ_SYNC_WORD_VALID,
                                            SX126X_IRQ_SYNC_WORD_VALID, SX126X_IRQ_NONE,
                                            SX126X_IRQ_NONE)) &&
           report("Image calibration", sx126x_cal_img_in_mhz(nullptr, 400, 410)) &&
           report("Boosted RX gain", enableBoostedRxGain()) &&
           report("Clear device errors", sx126x_clear_device_errors(nullptr));
}

bool Sx1262Receiver::startSearching() {
    bytesRead_ = 0;
    syncAtMs_ = 0;
    lastDrainAtMs_ = 0;
    rssiDbm_ = -127;
    state_ = State::Searching;

    sx126x_clear_irq_status(nullptr, SX126X_IRQ_ALL);

    const sx126x_status_t status = sx126xLongRxStart(nullptr, &longRx);
    if (status != SX126X_STATUS_OK) {
        Serial.printf("Unable to restart RX: %d\n", static_cast<int>(status));
        return false;
    }
    return true;
}

void Sx1262Receiver::onSyncDetected(uint32_t now) {
    sx126x_clear_irq_status(nullptr, SX126X_IRQ_SYNC_WORD_VALID);

    sx126x_pkt_status_gfsk_t status = {};
    if (sx126x_get_gfsk_pkt_status(nullptr, &status) == SX126X_STATUS_OK) {
        rssiDbm_ = status.rssi_sync;
    }

    bytesRead_ = 0;
    syncAtMs_ = now;
    lastDrainAtMs_ = now;
    state_ = State::Capturing;

    Serial.printf("\nSYNC DETECTED  RSSI %d dBm\n", static_cast<int>(rssiDbm_));
}

void Sx1262Receiver::update() {
    const uint32_t now = millis();

    if (state_ == State::Searching && digitalRead(BoardPins::RADIO_DIO1) == HIGH) {
        onSyncDetected(now);
    }

    if (state_ != State::Capturing) {
        return;
    }

    if (now - syncAtMs_ > RadioConfig::CAPTURE_TIMEOUT_MS) {
        abortCapture("capture timeout");
        return;
    }

    if (now - lastDrainAtMs_ < RadioConfig::DRAIN_INTERVAL_MS) {
        return;
    }
    lastDrainAtMs_ = now;

    if (!drainFifo()) {
        abortCapture("FIFO read failed");
        return;
    }

    // Once the rest of the frame fits in one hardware packet, set the real end.
    const size_t remaining = FRAME_BYTES - bytesRead_;
    if (remaining <= 255 &&
        sx126xLongRxPrepareFinal(nullptr, &longRx, static_cast<uint8_t>(remaining)) != SX126X_STATUS_OK) {
        abortCapture("final length setup failed");
        return;
    }

    if (bytesRead_ == FRAME_BYTES) {
        sx126xLongRxStop(nullptr);
        ++completedFrames_;
        state_ = State::Ready;

        Serial.printf("FRAME COMPLETE: %u bytes  RSSI %d dBm  TOTAL %lu\n",
                      static_cast<unsigned>(bytesRead_), static_cast<int>(rssiDbm_),
                      static_cast<unsigned long>(completedFrames_));
    }
}

bool Sx1262Receiver::drainFifo() {
    if (bytesRead_ >= FRAME_BYTES) {
        return true;
    }

    uint8_t chunkLength = 0;
    const sx126x_status_t status = sx126xLongRxReadPartial(
        nullptr, &longRx, frame_ + bytesRead_, FRAME_BYTES - bytesRead_, &chunkLength);

    if (status != SX126X_STATUS_OK || chunkLength == 0) {
        return false;
    }

    bytesRead_ += chunkLength;
    Serial.printf("FIFO READ: %u bytes  TOTAL: %u/%u\n", static_cast<unsigned>(chunkLength),
                  static_cast<unsigned>(bytesRead_), static_cast<unsigned>(FRAME_BYTES));
    return true;
}

void Sx1262Receiver::abortCapture(const char* reason) {
    ++abortedFrames_;
    Serial.printf("FRAME ABORTED: %s  bytes=%u  aborted=%lu\n", reason,
                  static_cast<unsigned>(bytesRead_), static_cast<unsigned long>(abortedFrames_));

    sx126xLongRxStop(nullptr);
    startSearching();
}

bool Sx1262Receiver::setFrequencyHz(uint32_t frequencyHz) {
    if (frequencyHz == frequencyHz_ && state_ == State::Searching) {
        return true;
    }

    // A held frame must be released before the radio can be retuned.
    if (state_ == State::Ready) {
        return false;
    }

    sx126xLongRxStop(nullptr);

    if (!report("Standby before retune", sx126x_set_standby(nullptr, SX126X_STANDBY_CFG_RC)) ||
        !report("Set RF frequency", sx126x_set_rf_freq(nullptr, frequencyHz))) {
        startSearching();
        return false;
    }

    frequencyHz_ = frequencyHz;
    Serial.printf("Receiver tuned: %.3f MHz\n", frequencyHz_ / 1000000.0);
    return startSearching();
}

void Sx1262Receiver::releaseFrame() {
    if (state_ == State::Ready) {
        startSearching();
    }
}
