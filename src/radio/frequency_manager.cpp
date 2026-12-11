#include "frequency_manager.h"

#include <string.h>

#include "../config/frequency_presets.h"
#include "../util/text.h"

using namespace FrequencyPresets;

namespace {
// NVS writes are slow, so wait for key presses to settle before saving.
constexpr uint32_t SAVE_DELAY_MS = 1500;

uint8_t countryIndexFor(const char* code) {
    for (uint8_t i = 0; i < COUNTRY_COUNT; ++i) {
        if (code != nullptr && strcmp(COUNTRIES[i], code) == 0) {
            return i;
        }
    }
    return COUNTRY_COUNT;
}

uint32_t snapManualFrequency(uint32_t hz) {
    if (hz < MANUAL_MIN_HZ) {
        return MANUAL_MIN_HZ;
    }
    if (hz > MANUAL_MAX_HZ) {
        return MANUAL_MAX_HZ;
    }
    const uint32_t steps = (hz - MANUAL_MIN_HZ + MANUAL_STEP_HZ / 2) / MANUAL_STEP_HZ;
    return MANUAL_MIN_HZ + steps * MANUAL_STEP_HZ;
}

void formatPresetLabel(uint8_t index, char* destination, size_t length) {
    if (index >= PRESET_COUNT) {
        copyText(destination, length, "Unknown site");
        return;
    }
    snprintf(destination, length, "%s %s", PRESETS[index].siteName, PRESETS[index].siteCode);
}
}

void FrequencyManager::begin() {
    preferencesOpen_ = preferences_.begin("sondefreq", false);

    countryIndex_ = countryIndexFor(DEFAULT_COUNTRY);
    if (countryIndex_ >= COUNTRY_COUNT) {
        countryIndex_ = 0;
    }
    presetIndex_ = presetForFrequency(DEFAULT_FREQUENCY_HZ);
    manualFrequencyHz_ = MANUAL_DEFAULT_HZ;

    loadSettings();

    bestPresetIndex_ = presetIndex_;
    bestFrequencyHz_ = currentFrequencyHz();
    lastTuneMs_ = millis();
}

void FrequencyManager::update() {
    if (!preferencesOpen_ || !savePending_ ||
        static_cast<int32_t>(millis() - saveDueMs_) < 0) {
        return;
    }

    savePending_ = false;
    preferences_.putString("country", country());
    preferences_.putBool("preset", presetMode_);
    preferences_.putUInt("manual", manualFrequencyHz_);
    preferences_.putUInt("presetHz", PRESETS[presetIndex_].frequencyHz);
}

void FrequencyManager::loadSettings() {
    if (!preferencesOpen_) {
        return;
    }

    const String storedCountry = preferences_.getString("country", DEFAULT_COUNTRY);
    const uint8_t index = countryIndexFor(storedCountry.c_str());
    if (index < COUNTRY_COUNT) {
        countryIndex_ = index;
    }

    presetMode_ = preferences_.getBool("preset", true);
    manualFrequencyHz_ = snapManualFrequency(preferences_.getUInt("manual", MANUAL_DEFAULT_HZ));
    presetIndex_ = presetForFrequency(preferences_.getUInt("presetHz", DEFAULT_FREQUENCY_HZ));
}

void FrequencyManager::scheduleSave() {
    if (preferencesOpen_) {
        savePending_ = true;
        saveDueMs_ = millis() + SAVE_DELAY_MS;
    }
}

void FrequencyManager::tuningChanged(bool stopScan) {
    locked_ = false;
    lockedSerial_[0] = '\0';
    if (stopScan) {
        scanEnabled_ = false;
    }
    scheduleSave();
}

const char* FrequencyManager::country() const {
    return COUNTRIES[countryIndex_];
}

uint32_t FrequencyManager::currentFrequencyHz() const {
    return presetMode_ ? PRESETS[presetIndex_].frequencyHz : manualFrequencyHz_;
}

uint32_t FrequencyManager::stepPreset(int8_t direction) {
    if (!presetMode_) {
        return stepManualFrequency(direction);
    }

    presetIndex_ = nextPresetInCountry(direction);
    tuningChanged(false);
    return currentFrequencyHz();
}

// Manual steps wrap around the allowed band.
uint32_t FrequencyManager::stepManualFrequency(int8_t steps) {
    int32_t next = static_cast<int32_t>(manualFrequencyHz_) +
                   steps * static_cast<int32_t>(MANUAL_STEP_HZ);

    if (next < static_cast<int32_t>(MANUAL_MIN_HZ)) {
        next = MANUAL_MAX_HZ;
    } else if (next > static_cast<int32_t>(MANUAL_MAX_HZ)) {
        next = MANUAL_MIN_HZ;
    }

    manualFrequencyHz_ = static_cast<uint32_t>(next);
    presetMode_ = false;
    tuningChanged(false);
    return currentFrequencyHz();
}

bool FrequencyManager::toggleScan() {
    scanEnabled_ = !scanEnabled_;
    locked_ = false;
    lockedSerial_[0] = '\0';

    if (scanEnabled_) {
        bestRssiDbm_ = -127;
        bestFrequencyHz_ = currentFrequencyHz();
        bestPresetIndex_ = presetIndex_;
        lastTuneMs_ = 0;  // retune straight away
    }
    return scanEnabled_;
}

bool FrequencyManager::toggleSourceMode() {
    presetMode_ = !presetMode_;
    tuningChanged(true);
    return presetMode_;
}

bool FrequencyManager::setPresetMode(bool enabled) {
    if (presetMode_ == enabled) {
        return false;
    }
    presetMode_ = enabled;
    tuningChanged(true);
    return true;
}

void FrequencyManager::selectCountry(uint8_t index) {
    countryIndex_ = index;
    presetIndex_ = firstPresetInCountry();
    tuningChanged(true);
}

bool FrequencyManager::selectNextCountry() {
    if (COUNTRY_COUNT == 0) {
        return false;
    }
    selectCountry(static_cast<uint8_t>((countryIndex_ + 1) % COUNTRY_COUNT));
    return true;
}

bool FrequencyManager::setCountry(const char* code) {
    const uint8_t index = countryIndexFor(code);
    if (index >= COUNTRY_COUNT || index == countryIndex_) {
        return false;
    }
    selectCountry(index);
    return true;
}

bool FrequencyManager::setManualFrequencyHz(uint32_t frequencyHz) {
    const uint32_t snapped = snapManualFrequency(frequencyHz);
    if (manualFrequencyHz_ == snapped && !presetMode_) {
        return false;
    }

    manualFrequencyHz_ = snapped;
    presetMode_ = false;
    tuningChanged(true);
    return true;
}

bool FrequencyManager::shouldAdvanceScan(bool receiverSearching, uint32_t nowMs) const {
    if (!scanEnabled_ || locked_ || !receiverSearching) {
        return false;
    }
    return lastTuneMs_ == 0 || nowMs - lastTuneMs_ >= SCAN_DWELL_MS;
}

// Scan steps are not saved: the stored frequency is the one the user chose.
uint32_t FrequencyManager::advanceScan(uint32_t nowMs) {
    if (presetMode_) {
        presetIndex_ = nextPresetInCountry(1);
    } else {
        manualFrequencyHz_ += MANUAL_STEP_HZ;
        if (manualFrequencyHz_ > MANUAL_MAX_HZ) {
            manualFrequencyHz_ = MANUAL_MIN_HZ;
        }
    }

    lastTuneMs_ = nowMs;
    return currentFrequencyHz();
}

void FrequencyManager::noteFrameRssi(int8_t rssiDbm) {
    if (rssiDbm > bestRssiDbm_) {
        bestRssiDbm_ = rssiDbm;
        bestFrequencyHz_ = currentFrequencyHz();
        bestPresetIndex_ = presetIndex_;
    }
}

// A good frame while scanning locks onto that sonde.
void FrequencyManager::noteValidFrame(const char* serial, int8_t rssiDbm, uint32_t nowMs) {
    noteFrameRssi(rssiDbm);
    lastTuneMs_ = nowMs;

    if (scanEnabled_) {
        scanEnabled_ = false;
        locked_ = true;
        copyText(lockedSerial_, serial);
    }
}

FrequencyStatus FrequencyManager::status(uint32_t nowMs) const {
    FrequencyStatus s;

    s.scanEnabled = scanEnabled_;
    s.locked = locked_;
    s.presetMode = presetMode_;
    s.presetIndex = positionInCountry(presetIndex_);
    s.presetCount = presetsInCountry();
    s.currentFrequencyHz = currentFrequencyHz();
    s.manualFrequencyHz = manualFrequencyHz_;
    s.msOnFrequency = nowMs >= lastTuneMs_ ? nowMs - lastTuneMs_ : 0;
    s.scanDwellMs = SCAN_DWELL_MS;
    s.scanStepHz = MANUAL_STEP_HZ;
    s.bestFrequencyHz = bestFrequencyHz_;
    s.bestRssiDbm = bestRssiDbm_;

    copyText(s.mode, locked_ ? "Locked" : scanEnabled_ ? "Scanning" : "Fixed");
    copyText(s.sourceMode, presetMode_ ? "Preset" : "Set Freq");
    copyText(s.lockedSerial, lockedSerial_);
    copyText(s.country, country());
    copyText(s.siteName, presetMode_ ? PRESETS[presetIndex_].siteName : "Set Freq");
    copyText(s.siteCode, presetMode_ ? PRESETS[presetIndex_].siteCode : "Manual");

    if (presetMode_) {
        formatPresetLabel(presetIndex_, s.presetLabel, sizeof(s.presetLabel));
    } else {
        copyText(s.presetLabel, "Set Freq Manual");
    }

    if (bestFrequencyHz_ != 0 && bestRssiDbm_ > -127) {
        formatPresetLabel(bestPresetIndex_, s.bestPresetLabel, sizeof(s.bestPresetLabel));
    }
    return s;
}

// Preset matching the frequency in the current country, else its first preset.
uint8_t FrequencyManager::presetForFrequency(uint32_t frequencyHz) const {
    for (uint8_t i = 0; i < PRESET_COUNT; ++i) {
        if (inCountry(i) && PRESETS[i].frequencyHz == frequencyHz) {
            return i;
        }
    }
    return firstPresetInCountry();
}

bool FrequencyManager::inCountry(uint8_t presetIndex) const {
    return presetIndex < PRESET_COUNT && strcmp(PRESETS[presetIndex].country, country()) == 0;
}

uint8_t FrequencyManager::firstPresetInCountry() const {
    for (uint8_t i = 0; i < PRESET_COUNT; ++i) {
        if (inCountry(i)) {
            return i;
        }
    }
    return 0;
}

uint8_t FrequencyManager::nextPresetInCountry(int8_t direction) const {
    int16_t index = presetIndex_;

    for (uint8_t attempt = 0; attempt < PRESET_COUNT; ++attempt) {
        index += direction >= 0 ? 1 : -1;
        if (index < 0) {
            index = PRESET_COUNT - 1;
        } else if (index >= PRESET_COUNT) {
            index = 0;
        }
        if (inCountry(static_cast<uint8_t>(index))) {
            return static_cast<uint8_t>(index);
        }
    }
    return firstPresetInCountry();
}

uint8_t FrequencyManager::positionInCountry(uint8_t presetIndex) const {
    uint8_t position = 0;
    for (uint8_t i = 0; i < PRESET_COUNT; ++i) {
        if (!inCountry(i)) {
            continue;
        }
        if (i == presetIndex) {
            return position;
        }
        ++position;
    }
    return 0;
}

uint8_t FrequencyManager::presetsInCountry() const {
    uint8_t count = 0;
    for (uint8_t i = 0; i < PRESET_COUNT; ++i) {
        if (inCountry(i)) {
            ++count;
        }
    }
    return count > 0 ? count : 1;
}
