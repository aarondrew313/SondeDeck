#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "../models/frequency_status.h"

// Owns the tuning choice: preset or manual frequency, the selected country,
// and the scanner that steps through frequencies until a sonde is heard.
// Settings persist to NVS shortly after they stop changing.
class FrequencyManager {
public:
    void begin();
    void update();

    uint32_t currentFrequencyHz() const;

    // Next/previous preset, or one manual step in manual mode.
    uint32_t selectNextPreset() { return stepPreset(1); }
    uint32_t selectPreviousPreset() { return stepPreset(-1); }

    bool toggleScan();
    bool toggleSourceMode();
    bool setPresetMode(bool enabled);
    bool selectNextCountry();
    bool setCountry(const char* country);
    bool setManualFrequencyHz(uint32_t frequencyHz);

    bool shouldAdvanceScan(bool receiverSearching, uint32_t nowMs) const;
    uint32_t advanceScan(uint32_t nowMs);

    void noteTuned(uint32_t nowMs) { lastTuneMs_ = nowMs; }
    void noteFrameRssi(int8_t rssiDbm);
    void noteValidFrame(const char* serial, int8_t rssiDbm, uint32_t nowMs);

    FrequencyStatus status(uint32_t nowMs) const;

private:
    const char* country() const;
    uint32_t stepPreset(int8_t direction);
    uint32_t stepManualFrequency(int8_t steps);
    void selectCountry(uint8_t index);

    // Clears any lock, optionally stops scanning, and schedules a save.
    void tuningChanged(bool stopScan);
    void scheduleSave();
    void loadSettings();
    uint8_t presetForFrequency(uint32_t frequencyHz) const;

    bool inCountry(uint8_t presetIndex) const;
    uint8_t firstPresetInCountry() const;
    uint8_t nextPresetInCountry(int8_t direction) const;
    uint8_t positionInCountry(uint8_t presetIndex) const;
    uint8_t presetsInCountry() const;

    Preferences preferences_;
    bool preferencesOpen_ = false;
    bool savePending_ = false;
    uint32_t saveDueMs_ = 0;

    uint8_t countryIndex_ = 0;
    uint8_t presetIndex_ = 0;
    uint32_t manualFrequencyHz_ = 0;
    bool presetMode_ = true;

    bool scanEnabled_ = false;
    bool locked_ = false;
    char lockedSerial_[12] = "";
    uint32_t lastTuneMs_ = 0;

    // Strongest frame since scanning last started.
    int8_t bestRssiDbm_ = -127;
    uint32_t bestFrequencyHz_ = 0;
    uint8_t bestPresetIndex_ = 0;
};
