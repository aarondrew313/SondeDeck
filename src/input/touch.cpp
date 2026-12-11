#include "touch.h"

#include <Wire.h>
#include <TouchDrv.hpp>

#include "../config/board_pins.h"

namespace {
constexpr uint8_t GT911_ADDRESSES[] = {0x5D, 0x14};

// A press counts as a tap if it is short and barely moves.
constexpr uint32_t TAP_MAX_MS = 650;
constexpr int16_t TAP_MAX_MOVE = 20;
constexpr int16_t MOVE_THRESHOLD = 2;

TouchDrvGT911 touch;
}

bool TouchInput::begin() {
    Serial.println("TOUCH: starting GT911 input");

    pinMode(BoardPins::TOUCH_INT, INPUT);
    Wire.begin(BoardPins::I2C_SDA, BoardPins::I2C_SCL);
    Wire.setClock(400000);

    touch.setPins(-1, BoardPins::TOUCH_INT);

    for (const uint8_t address : GT911_ADDRESSES) {
        if (!touch.begin(Wire, address)) {
            continue;
        }

        // The panel is mounted portrait; rotate into the UI's landscape frame.
        touch.setMaxCoordinates(Screen::WIDTH, Screen::HEIGHT);
        touch.setSwapXY(true);
        touch.setMirrorXY(false, true);
        available_ = true;

        Serial.printf(
            "TOUCH: GT911 ready at 0x%02X int=%u size=%dx%d\n",
            address,
            BoardPins::TOUCH_INT,
            Screen::WIDTH,
            Screen::HEIGHT
        );
        return true;
    }

    available_ = false;
    Serial.println("TOUCH: GT911 not detected, continuing without touch");
    return false;
}

TouchEvent TouchInput::poll() {
    TouchEvent event;

    if (!available_) {
        return event;
    }

    const uint32_t now = millis();

    if (!touch.isPressed()) {
        if (pressed_) {
            const uint32_t heldMs = now >= pressMs_ ? now - pressMs_ : 0;
            const bool stayedPut = abs(lastX_ - pressX_) <= TAP_MAX_MOVE &&
                                   abs(lastY_ - pressY_) <= TAP_MAX_MOVE;

            event.type = heldMs <= TAP_MAX_MS && stayedPut ? TouchEventType::Tap
                                                           : TouchEventType::Up;
            event.x = lastX_;
            event.y = lastY_;
        }

        pressed_ = false;
        return event;
    }

    const TouchPoints& points = touch.getTouchPoints();
    if (points.getPointCount() == 0) {
        return event;
    }

    event.x = points.getPoint(0).x;
    event.y = points.getPoint(0).y;

    if (!pressed_) {
        pressed_ = true;
        pressMs_ = now;
        pressX_ = lastX_ = event.x;
        pressY_ = lastY_ = event.y;
        event.type = TouchEventType::Down;
        return event;
    }

    const bool moved = abs(event.x - lastX_) > MOVE_THRESHOLD ||
                       abs(event.y - lastY_) > MOVE_THRESHOLD;
    lastX_ = event.x;
    lastY_ = event.y;

    if (moved) {
        event.type = TouchEventType::Move;
    }

    return event;
}
