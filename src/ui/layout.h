#pragma once

#include <stdint.h>

#include "../config/board_pins.h"

// Screen geometry shared by drawing and touch hit-testing.
namespace Layout {

struct Rect {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;

    bool contains(int16_t px, int16_t py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};

// Home page: 4 x 2 grid of tiles.
constexpr int16_t TILE_W = 74;
constexpr int16_t TILE_H = 70;
constexpr int16_t TILE_LEFT = 6;
constexpr int16_t TILE_TOP = 38;
constexpr int16_t TILE_GAP_X = 5;
constexpr int16_t TILE_GAP_Y = 9;

inline Rect homeTileRect(uint8_t index) {
    return {static_cast<int16_t>(TILE_LEFT + (index % 4) * (TILE_W + TILE_GAP_X)),
            static_cast<int16_t>(TILE_TOP + (index / 4) * (TILE_H + TILE_GAP_Y)), TILE_W, TILE_H};
}

inline int8_t homeTileAt(int16_t x, int16_t y) {
    for (uint8_t i = 0; i < 8; ++i) {
        if (homeTileRect(i).contains(x, y)) {
            return static_cast<int8_t>(i);
        }
    }
    return -1;
}

// Footer bar. Buttons are drawn smaller than their touch zones so they are
// easy to hit with a finger.
constexpr int16_t FOOTER_TOP = Screen::HEIGHT - 25;
constexpr Rect WEB_BUTTON  = {8,   Screen::HEIGHT - 22, 54, 18};
constexpr Rect HOME_BUTTON = {132, Screen::HEIGHT - 22, 56, 18};
constexpr Rect INFO_BUTTON = {258, Screen::HEIGHT - 22, 54, 18};

constexpr Rect WEB_TOUCH_ZONE  = {0,   215, 72, 25};
constexpr Rect HOME_TOUCH_ZONE = {118, 215, 84, 25};
constexpr Rect INFO_TOUCH_ZONE = {248, 215, 72, 25};

}
