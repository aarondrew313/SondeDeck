#pragma once

#include <Arduino.h>

// Screen and keyboard brightness levels plus the auto-dim state.
class BacklightSettings {
public:
    uint8_t screenPercent() const;
    uint8_t keyboardPercent() const;

    // Screen brightness after auto-dim is applied.
    uint8_t effectiveScreenPercent() const;

    bool autoDimEnabled() const { return autoDimEnabled_; }
    bool dimmed() const { return dimmed_; }
    uint32_t dimTimeoutMs() const;

    void cycleScreen();
    void cycleKeyboard();
    void toggleAutoDim();

    // Returns true if the dimmed state actually changed.
    bool setDimmed(bool dimmed);

private:
    uint8_t screenLevel_ = 2;
    uint8_t keyboardLevel_ = 0;
    bool autoDimEnabled_ = false;
    bool dimmed_ = false;
};
