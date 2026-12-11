#include "trackball.h"

#include "../config/board_pins.h"

namespace {
constexpr uint32_t PRESS_DEBOUNCE_MS = 300;
}

void Trackball::begin() {
    pinMode(BoardPins::TRACKBALL_PRESS, INPUT_PULLUP);
}

bool Trackball::pressed() {
    const uint32_t now = millis();
    const bool down = digitalRead(BoardPins::TRACKBALL_PRESS) == LOW;

    if (!down) {
        wasDown_ = false;
        return false;
    }

    if (!wasDown_ && now - lastPressMs_ >= PRESS_DEBOUNCE_MS) {
        wasDown_ = true;
        lastPressMs_ = now;
        return true;
    }

    return false;
}
