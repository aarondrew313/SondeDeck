#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "../models/frequency_status.h"

class FrequencyManager {
public:
    void begin();
    void update();

    uint32_t currentFrequencyHz() const;
    uint32_t manualFrequencyHz() const;
    const char* currentCountry() const;
    const char* currentSiteName() const;
    const char* currentSiteCode() const;
    const char* currentPresetLabel() const;

    uint32_t selectNextPreset();
    uint32_t selectPreviousPreset();

    bool toggleScan();
    void stopScan();

    bool scanEnabled() const;
    bool locked() const;
    bool presetMode() const;

    bool toggleSourceMode();
    bool setPresetMode(bool enabled);

    bool selectNextCountry();
    bool selectPreviousCountry();
    bool setCountry(const char* country);

    bool setManualFrequencyHz(uint32_t frequencyHz);
    uint32_t adjustManualFrequency(int8_t steps);

    bool shouldAdvanceScan(bool receiverSearching, uint32_t nowMs) const;
    uint32_t advanceScan(uint32_t nowMs);

    void noteTuned(uint32_t nowMs);
    void noteFrameRssi(int8_t rssiDbm);
    void noteValidFrame(const char* serial, int8_t rssiDbm, uint32_t nowMs);

    FrequencyStatus status(uint32_t nowMs) const;

private:
    void loadSettings();
    void saveSettings();

    void findDefaultPreset();
    bool countryMatches(uint8_t presetIndex) const;
    uint8_t firstPresetForCountry() const;
    uint8_t presetPositionInCountry(uint8_t presetIndex) const;
    uint8_t presetCountForCountry() const;
    uint8_t nextPresetInCountry(int8_t direction) const;
    uint8_t countryIndexForCode(const char* country) const;

    void copySerial(const char* serial);
    void resetLock();
    uint32_t clampManualFrequency(uint32_t frequencyHz) const;
    void copyLabelForPreset(uint8_t index, char* destination, size_t length) const;

    Preferences preferences_;
    bool preferencesOpen_ = false;
    bool settingsDirty_ = false;
    uint32_t settingsSaveDueMs_ = 0;

    uint8_t presetIndex_ = 0;
    uint8_t bestPresetIndex_ = 0;
    uint8_t countryIndex_ = 0;

    bool presetMode_ = true;
    bool scanEnabled_ = false;
    bool locked_ = false;

    uint32_t manualFrequencyHz_ = 405700000UL;
    uint32_t lastTuneMs_ = 0;

    int8_t lastRssiDbm_ = -127;
    int8_t bestRssiDbm_ = -127;
    uint32_t bestFrequencyHz_ = 0;

    char lockedSerial_[12] = "";
};
