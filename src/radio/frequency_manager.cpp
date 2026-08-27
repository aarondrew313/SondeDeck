#include "frequency_manager.h"

#include <string.h>

#include "../config/frequency_config.h"

namespace {
constexpr uint32_t SETTINGS_SAVE_DELAY_MS = 1500;

void safeCopy(char* destination, size_t destinationLength, const char* source) {
    if (destinationLength == 0) {
        return;
    }

    if (source == nullptr) {
        source = "";
    }

    strncpy(destination, source, destinationLength - 1);
    destination[destinationLength - 1] = '\0';
}

bool sameText(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) {
        return false;
    }

    return strcmp(a, b) == 0;
}
}

void FrequencyManager::begin() {
    preferencesOpen_ = preferences_.begin("sondefreq", false);

    findDefaultPreset();
    loadSettings();

    bestPresetIndex_ = presetIndex_;
    scanEnabled_ = false;
    locked_ = false;
    lastTuneMs_ = millis();
    lastRssiDbm_ = -127;
    bestRssiDbm_ = -127;
    bestFrequencyHz_ = currentFrequencyHz();
    lockedSerial_[0] = '\0';
}

void FrequencyManager::update() {
    if (!preferencesOpen_ || !settingsDirty_) {
        return;
    }

    const int32_t due =
        static_cast<int32_t>(millis() - settingsSaveDueMs_);

    if (due < 0) {
        return;
    }

    settingsDirty_ = false;

    preferences_.putString("country", currentCountry());
    preferences_.putBool("preset", presetMode_);
    preferences_.putUInt("manual", manualFrequencyHz_);
    preferences_.putUInt("presetHz", FrequencyConfig::PRESETS[presetIndex_].frequencyHz);
}


uint32_t FrequencyManager::currentFrequencyHz() const {
    return presetMode_
        ? FrequencyConfig::PRESETS[presetIndex_].frequencyHz
        : manualFrequencyHz_;
}

uint32_t FrequencyManager::manualFrequencyHz() const {
    return manualFrequencyHz_;
}

const char* FrequencyManager::currentCountry() const {
    return FrequencyConfig::COUNTRIES[countryIndex_];
}

const char* FrequencyManager::currentSiteName() const {
    return presetMode_ ? FrequencyConfig::PRESETS[presetIndex_].siteName : "Set Freq";
}

const char* FrequencyManager::currentSiteCode() const {
    return presetMode_ ? FrequencyConfig::PRESETS[presetIndex_].siteCode : "Manual";
}

const char* FrequencyManager::currentPresetLabel() const {
    static char label[40];
    copyLabelForPreset(presetIndex_, label, sizeof(label));
    return label;
}

uint32_t FrequencyManager::selectNextPreset() {
    resetLock();

    if (!presetMode_) {
        return adjustManualFrequency(1);
    }

    presetIndex_ = nextPresetInCountry(1);
    saveSettings();
    return currentFrequencyHz();
}

uint32_t FrequencyManager::selectPreviousPreset() {
    resetLock();

    if (!presetMode_) {
        return adjustManualFrequency(-1);
    }

    presetIndex_ = nextPresetInCountry(-1);
    saveSettings();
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
        lastTuneMs_ = 0;
    }

    return scanEnabled_;
}

void FrequencyManager::stopScan() {
    scanEnabled_ = false;
    locked_ = false;
    lockedSerial_[0] = '\0';
}

bool FrequencyManager::scanEnabled() const {
    return scanEnabled_;
}

bool FrequencyManager::locked() const {
    return locked_;
}

bool FrequencyManager::presetMode() const {
    return presetMode_;
}

bool FrequencyManager::toggleSourceMode() {
    presetMode_ = !presetMode_;
    resetLock();
    scanEnabled_ = false;
    saveSettings();
    return presetMode_;
}

bool FrequencyManager::setPresetMode(bool enabled) {
    if (presetMode_ == enabled) {
        return false;
    }

    presetMode_ = enabled;
    resetLock();
    scanEnabled_ = false;
    saveSettings();
    return true;
}

bool FrequencyManager::selectNextCountry() {
    if (FrequencyConfig::COUNTRY_COUNT == 0) {
        return false;
    }

    countryIndex_ =
        static_cast<uint8_t>((countryIndex_ + 1) % FrequencyConfig::COUNTRY_COUNT);
    presetIndex_ = firstPresetForCountry();
    resetLock();
    scanEnabled_ = false;
    saveSettings();
    return true;
}

bool FrequencyManager::selectPreviousCountry() {
    if (FrequencyConfig::COUNTRY_COUNT == 0) {
        return false;
    }

    if (countryIndex_ == 0) {
        countryIndex_ = FrequencyConfig::COUNTRY_COUNT - 1;
    } else {
        --countryIndex_;
    }

    presetIndex_ = firstPresetForCountry();
    resetLock();
    scanEnabled_ = false;
    saveSettings();
    return true;
}

bool FrequencyManager::setCountry(const char* country) {
    const uint8_t nextIndex = countryIndexForCode(country);

    if (nextIndex >= FrequencyConfig::COUNTRY_COUNT) {
        return false;
    }

    if (nextIndex == countryIndex_) {
        return false;
    }

    countryIndex_ = nextIndex;
    presetIndex_ = firstPresetForCountry();
    resetLock();
    scanEnabled_ = false;
    saveSettings();
    return true;
}

bool FrequencyManager::setManualFrequencyHz(uint32_t frequencyHz) {
    const uint32_t clamped = clampManualFrequency(frequencyHz);

    if (manualFrequencyHz_ == clamped && !presetMode_) {
        return false;
    }

    manualFrequencyHz_ = clamped;
    presetMode_ = false;
    resetLock();
    scanEnabled_ = false;
    saveSettings();
    return true;
}

uint32_t FrequencyManager::adjustManualFrequency(int8_t steps) {
    int32_t next = static_cast<int32_t>(manualFrequencyHz_) +
        static_cast<int32_t>(steps) * static_cast<int32_t>(FrequencyConfig::MANUAL_STEP_HZ);

    if (next < static_cast<int32_t>(FrequencyConfig::MANUAL_MIN_FREQUENCY_HZ)) {
        next = static_cast<int32_t>(FrequencyConfig::MANUAL_MAX_FREQUENCY_HZ);
    } else if (next > static_cast<int32_t>(FrequencyConfig::MANUAL_MAX_FREQUENCY_HZ)) {
        next = static_cast<int32_t>(FrequencyConfig::MANUAL_MIN_FREQUENCY_HZ);
    }

    manualFrequencyHz_ = static_cast<uint32_t>(next);
    presetMode_ = false;
    resetLock();
    saveSettings();
    return currentFrequencyHz();
}

bool FrequencyManager::shouldAdvanceScan(bool receiverSearching, uint32_t nowMs) const {
    if (!scanEnabled_ || locked_ || !receiverSearching) {
        return false;
    }

    if (lastTuneMs_ == 0) {
        return true;
    }

    return nowMs - lastTuneMs_ >= FrequencyConfig::SCAN_DWELL_MS;
}

uint32_t FrequencyManager::advanceScan(uint32_t nowMs) {
    if (presetMode_) {
        presetIndex_ = nextPresetInCountry(1);
    } else {
        uint32_t next = manualFrequencyHz_ + FrequencyConfig::MANUAL_STEP_HZ;

        if (next > FrequencyConfig::MANUAL_MAX_FREQUENCY_HZ) {
            next = FrequencyConfig::MANUAL_MIN_FREQUENCY_HZ;
        }

        manualFrequencyHz_ = next;
    }

    lastTuneMs_ = nowMs;
    lastRssiDbm_ = -127;

    return currentFrequencyHz();
}

void FrequencyManager::noteTuned(uint32_t nowMs) {
    lastTuneMs_ = nowMs;
    lastRssiDbm_ = -127;
}

void FrequencyManager::noteFrameRssi(int8_t rssiDbm) {
    lastRssiDbm_ = rssiDbm;

    if (rssiDbm > bestRssiDbm_) {
        bestRssiDbm_ = rssiDbm;
        bestFrequencyHz_ = currentFrequencyHz();
        bestPresetIndex_ = presetIndex_;
    }
}

void FrequencyManager::noteValidFrame(
    const char* serial,
    int8_t rssiDbm,
    uint32_t nowMs
) {
    noteFrameRssi(rssiDbm);
    lastTuneMs_ = nowMs;

    if (scanEnabled_) {
        scanEnabled_ = false;
        locked_ = true;
        copySerial(serial);
    }
}

FrequencyStatus FrequencyManager::status(uint32_t nowMs) const {
    FrequencyStatus value;

    value.scanEnabled = scanEnabled_;
    value.locked = locked_;
    value.presetMode = presetMode_;
    value.manualMode = !presetMode_;
    value.presetIndex = presetPositionInCountry(presetIndex_);
    value.presetCount = presetCountForCountry();
    value.countryIndex = countryIndex_;
    value.countryCount = FrequencyConfig::COUNTRY_COUNT;
    value.currentFrequencyHz = currentFrequencyHz();
    value.manualFrequencyHz = manualFrequencyHz_;
    value.bestFrequencyHz = bestFrequencyHz_;
    value.scanDwellMs = FrequencyConfig::SCAN_DWELL_MS;
    value.scanStepHz = FrequencyConfig::MANUAL_STEP_HZ;
    value.msOnFrequency =
        nowMs >= lastTuneMs_
            ? nowMs - lastTuneMs_
            : 0;

    value.lastRssiDbm = lastRssiDbm_;
    value.bestRssiDbm = bestRssiDbm_;

    if (locked_) {
        safeCopy(value.mode, sizeof(value.mode), "Locked");
    } else if (scanEnabled_) {
        safeCopy(value.mode, sizeof(value.mode), "Scanning");
    } else {
        safeCopy(value.mode, sizeof(value.mode), "Fixed");
    }

    safeCopy(value.sourceMode, sizeof(value.sourceMode), presetMode_ ? "Preset" : "Set Freq");
    safeCopy(value.lockedSerial, sizeof(value.lockedSerial), lockedSerial_);
    safeCopy(value.currentCountry, sizeof(value.currentCountry), currentCountry());
    safeCopy(value.currentSiteName, sizeof(value.currentSiteName), currentSiteName());
    safeCopy(value.currentSiteCode, sizeof(value.currentSiteCode), currentSiteCode());

    if (presetMode_) {
        copyLabelForPreset(presetIndex_, value.currentPresetLabel, sizeof(value.currentPresetLabel));
    } else {
        safeCopy(value.currentPresetLabel, sizeof(value.currentPresetLabel), "Set Freq Manual");
    }

    if (bestFrequencyHz_ != 0 && bestRssiDbm_ > -127) {
        safeCopy(value.bestCountry, sizeof(value.bestCountry), FrequencyConfig::PRESETS[bestPresetIndex_].country);
        safeCopy(value.bestSiteName, sizeof(value.bestSiteName), FrequencyConfig::PRESETS[bestPresetIndex_].siteName);
        safeCopy(value.bestSiteCode, sizeof(value.bestSiteCode), FrequencyConfig::PRESETS[bestPresetIndex_].siteCode);
        copyLabelForPreset(bestPresetIndex_, value.bestPresetLabel, sizeof(value.bestPresetLabel));
    }

    return value;
}

void FrequencyManager::loadSettings() {
    if (!preferencesOpen_) {
        return;
    }

    const String country = preferences_.getString("country", FrequencyConfig::DEFAULT_COUNTRY);
    const uint8_t storedCountry = countryIndexForCode(country.c_str());

    if (storedCountry < FrequencyConfig::COUNTRY_COUNT) {
        countryIndex_ = storedCountry;
    }

    presetMode_ = preferences_.getBool("preset", true);
    manualFrequencyHz_ = clampManualFrequency(
        preferences_.getUInt("manual", FrequencyConfig::MANUAL_DEFAULT_FREQUENCY_HZ)
    );

    const uint32_t storedPresetFrequency =
        preferences_.getUInt("presetHz", FrequencyConfig::DEFAULT_FREQUENCY_HZ);

    presetIndex_ = firstPresetForCountry();

    for (uint8_t i = 0; i < FrequencyConfig::PRESET_COUNT; ++i) {
        if (countryMatches(i) &&
            FrequencyConfig::PRESETS[i].frequencyHz == storedPresetFrequency) {
            presetIndex_ = i;
            break;
        }
    }
}

void FrequencyManager::saveSettings() {
    if (!preferencesOpen_) {
        return;
    }

    // NVS writes are slow enough to be noticeable if they happen on every
    // Z/X/G/V step. Save shortly after changes settle instead.
    settingsDirty_ = true;
    settingsSaveDueMs_ = millis() + SETTINGS_SAVE_DELAY_MS;
}

void FrequencyManager::findDefaultPreset() {
    countryIndex_ = countryIndexForCode(FrequencyConfig::DEFAULT_COUNTRY);

    if (countryIndex_ >= FrequencyConfig::COUNTRY_COUNT) {
        countryIndex_ = 0;
    }

    presetIndex_ = firstPresetForCountry();

    for (uint8_t i = 0; i < FrequencyConfig::PRESET_COUNT; ++i) {
        if (countryMatches(i) &&
            FrequencyConfig::PRESETS[i].frequencyHz == FrequencyConfig::DEFAULT_FREQUENCY_HZ) {
            presetIndex_ = i;
            return;
        }
    }
}

bool FrequencyManager::countryMatches(uint8_t presetIndex) const {
    if (presetIndex >= FrequencyConfig::PRESET_COUNT) {
        return false;
    }

    return sameText(FrequencyConfig::PRESETS[presetIndex].country, currentCountry());
}

uint8_t FrequencyManager::firstPresetForCountry() const {
    for (uint8_t i = 0; i < FrequencyConfig::PRESET_COUNT; ++i) {
        if (countryMatches(i)) {
            return i;
        }
    }

    return 0;
}

uint8_t FrequencyManager::presetPositionInCountry(uint8_t presetIndex) const {
    uint8_t position = 0;

    for (uint8_t i = 0; i < FrequencyConfig::PRESET_COUNT; ++i) {
        if (!countryMatches(i)) {
            continue;
        }

        if (i == presetIndex) {
            return position;
        }

        ++position;
    }

    return 0;
}

uint8_t FrequencyManager::presetCountForCountry() const {
    uint8_t count = 0;

    for (uint8_t i = 0; i < FrequencyConfig::PRESET_COUNT; ++i) {
        if (countryMatches(i)) {
            ++count;
        }
    }

    return count > 0 ? count : 1;
}

uint8_t FrequencyManager::nextPresetInCountry(int8_t direction) const {
    if (FrequencyConfig::PRESET_COUNT == 0) {
        return 0;
    }

    int16_t index = presetIndex_;

    for (uint8_t attempts = 0; attempts < FrequencyConfig::PRESET_COUNT; ++attempts) {
        index += direction >= 0 ? 1 : -1;

        if (index < 0) {
            index = FrequencyConfig::PRESET_COUNT - 1;
        } else if (index >= FrequencyConfig::PRESET_COUNT) {
            index = 0;
        }

        if (countryMatches(static_cast<uint8_t>(index))) {
            return static_cast<uint8_t>(index);
        }
    }

    return firstPresetForCountry();
}

uint8_t FrequencyManager::countryIndexForCode(const char* country) const {
    for (uint8_t i = 0; i < FrequencyConfig::COUNTRY_COUNT; ++i) {
        if (sameText(FrequencyConfig::COUNTRIES[i], country)) {
            return i;
        }
    }

    return FrequencyConfig::COUNTRY_COUNT;
}

void FrequencyManager::copySerial(const char* serial) {
    safeCopy(lockedSerial_, sizeof(lockedSerial_), serial);
}

void FrequencyManager::resetLock() {
    locked_ = false;
    lockedSerial_[0] = '\0';
}

uint32_t FrequencyManager::clampManualFrequency(uint32_t frequencyHz) const {
    if (frequencyHz < FrequencyConfig::MANUAL_MIN_FREQUENCY_HZ) {
        return FrequencyConfig::MANUAL_MIN_FREQUENCY_HZ;
    }

    if (frequencyHz > FrequencyConfig::MANUAL_MAX_FREQUENCY_HZ) {
        return FrequencyConfig::MANUAL_MAX_FREQUENCY_HZ;
    }

    const uint32_t offset = frequencyHz - FrequencyConfig::MANUAL_MIN_FREQUENCY_HZ;
    const uint32_t steps =
        (offset + FrequencyConfig::MANUAL_STEP_HZ / 2) / FrequencyConfig::MANUAL_STEP_HZ;

    return FrequencyConfig::MANUAL_MIN_FREQUENCY_HZ +
        steps * FrequencyConfig::MANUAL_STEP_HZ;
}

void FrequencyManager::copyLabelForPreset(uint8_t index, char* destination, size_t length) const {
    if (index >= FrequencyConfig::PRESET_COUNT) {
        safeCopy(destination, length, "Unknown site");
        return;
    }

    snprintf(
        destination,
        length,
        "%s %s",
        FrequencyConfig::PRESETS[index].siteName,
        FrequencyConfig::PRESETS[index].siteCode
    );
}
