#include "backlight_settings.h"

namespace {
constexpr uint8_t SCREEN_LEVELS[] = {25, 50, 75, 100};
constexpr uint8_t KEYBOARD_LEVELS[] = {0, 25, 50, 75, 100};
constexpr uint8_t SCREEN_LEVEL_COUNT = sizeof(SCREEN_LEVELS);
constexpr uint8_t KEYBOARD_LEVEL_COUNT = sizeof(KEYBOARD_LEVELS);

constexpr uint8_t DIMMED_SCREEN_PERCENT = 12;
constexpr uint32_t DIM_TIMEOUT_MS = 60000;
}

uint8_t BacklightSettings::screenPercent() const {
    return SCREEN_LEVELS[screenLevel_];
}

uint8_t BacklightSettings::keyboardPercent() const {
    return KEYBOARD_LEVELS[keyboardLevel_];
}

uint8_t BacklightSettings::effectiveScreenPercent() const {
    return dimmed_ ? DIMMED_SCREEN_PERCENT : screenPercent();
}

uint32_t BacklightSettings::dimTimeoutMs() const {
    return DIM_TIMEOUT_MS;
}

void BacklightSettings::cycleScreen() {
    screenLevel_ = (screenLevel_ + 1) % SCREEN_LEVEL_COUNT;
    dimmed_ = false;
}

void BacklightSettings::cycleKeyboard() {
    keyboardLevel_ = (keyboardLevel_ + 1) % KEYBOARD_LEVEL_COUNT;
}

void BacklightSettings::toggleAutoDim() {
    autoDimEnabled_ = !autoDimEnabled_;

    if (!autoDimEnabled_) {
        dimmed_ = false;
    }
}

bool BacklightSettings::setDimmed(bool dimmed) {
    if (!autoDimEnabled_) {
        dimmed = false;
    }

    if (dimmed_ == dimmed) {
        return false;
    }

    dimmed_ = dimmed;
    return true;
}
