#pragma once

#include <Arduino.h>

#include "../config/frequency_presets.h"
#include "../config/radio_config.h"

// Hunts for the RS41 sync word, then captures the 312 bytes that follow it.
// A captured frame stays held until releaseFrame() restarts the search.
class Sx1262Receiver {
public:
    bool begin();
    void update();

    bool setFrequencyHz(uint32_t frequencyHz);
    uint32_t frequencyHz() const { return frequencyHz_; }
    bool isSearching() const { return state_ == State::Searching; }

    bool frameAvailable() const { return state_ == State::Ready; }
    const uint8_t* frameData() const { return frame_; }
    size_t frameLength() const { return bytesRead_; }
    int8_t frameRssi() const { return rssiDbm_; }
    void releaseFrame();

private:
    enum class State { Searching, Capturing, Ready };

    bool configureRadio();
    bool startSearching();
    void onSyncDetected(uint32_t now);
    bool drainFifo();
    void abortCapture(const char* reason);

    State state_ = State::Searching;
    uint32_t frequencyHz_ = FrequencyPresets::DEFAULT_FREQUENCY_HZ;

    uint8_t frame_[RadioConfig::CAPTURED_FRAME_BYTES] = {};
    size_t bytesRead_ = 0;
    uint32_t syncAtMs_ = 0;
    uint32_t lastDrainAtMs_ = 0;
    int8_t rssiDbm_ = -127;

    uint32_t completedFrames_ = 0;
    uint32_t abortedFrames_ = 0;
};
