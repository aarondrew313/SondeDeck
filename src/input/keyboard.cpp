#include "keyboard.h"

#include <Wire.h>

#include "../config/board_pins.h"

namespace {
constexpr uint8_t CMD_BACKLIGHT = 0x01;
constexpr uint8_t CMD_DEFAULT_BACKLIGHT = 0x02;

// Brightest level the keyboard MCU accepts.
constexpr uint8_t BACKLIGHT_MAX_RAW = 180;

constexpr uint32_t CONTINUE_DEBOUNCE_MS = 250;
}

void TDeckKeyboard::begin() {
    Wire.begin(BoardPins::I2C_SDA, BoardPins::I2C_SCL);
    Wire.setClock(400000);

    sendCommand(CMD_DEFAULT_BACKLIGHT, 120);
    sendCommand(CMD_BACKLIGHT, 0);
}

char TDeckKeyboard::readKey() {
    Wire.requestFrom(BoardPins::KEYBOARD_ADDR, static_cast<uint8_t>(1));

    if (Wire.available() < 1) {
        return 0;
    }

    return static_cast<char>(Wire.read());
}

bool TDeckKeyboard::continuePressed() {
    const char key = readKey();

    if (key != ' ' && key != '\r' && key != '\n') {
        return false;
    }

    const uint32_t now = millis();

    if (now - lastContinueMs_ < CONTINUE_DEBOUNCE_MS) {
        return false;
    }

    lastContinueMs_ = now;
    return true;
}

void TDeckKeyboard::setBacklightPercent(uint8_t percent) {
    if (percent > 100) {
        percent = 100;
    }

    sendCommand(CMD_BACKLIGHT, static_cast<uint8_t>((BACKLIGHT_MAX_RAW * percent) / 100U));
}

void TDeckKeyboard::sendCommand(uint8_t command, uint8_t value) {
    Wire.beginTransmission(BoardPins::KEYBOARD_ADDR);
    Wire.write(command);
    Wire.write(value);
    Wire.endTransmission();
}
