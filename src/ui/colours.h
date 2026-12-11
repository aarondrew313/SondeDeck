#pragma once

#include <stdint.h>

namespace Colour {
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

constexpr uint16_t BLACK     = 0x0000;
constexpr uint16_t WHITE     = 0xFFFF;
constexpr uint16_t GREEN     = rgb565(0, 255, 102);
constexpr uint16_t AMBER     = rgb565(255, 180, 0);
constexpr uint16_t RED       = rgb565(255, 60, 60);
constexpr uint16_t GREY      = rgb565(130, 130, 130);
constexpr uint16_t DARK_GREY = rgb565(48, 48, 48);
}
