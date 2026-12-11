#pragma once

#include <Arduino.h>

enum class TouchEventType {
    None,
    Down,
    Move,
    Up,
    Tap
};

struct TouchEvent {
    TouchEventType type = TouchEventType::None;
    int16_t x = -1;
    int16_t y = -1;
};

// GT911 touch panel, reported in screen (landscape) coordinates.
class TouchInput {
public:
    bool begin();
    TouchEvent poll();

    bool available() const { return available_; }

private:
    bool available_ = false;
    bool pressed_ = false;
    int16_t lastX_ = -1;
    int16_t lastY_ = -1;
    int16_t pressX_ = -1;
    int16_t pressY_ = -1;
    uint32_t pressMs_ = 0;
};
