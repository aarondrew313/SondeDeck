#pragma once

#include <Arduino.h>

// Trackball centre button only.
class Trackball {
public:
    void begin();

    // True once per press, debounced.
    bool pressed();

private:
    uint32_t lastPressMs_ = 0;
    bool wasDown_ = false;
};
