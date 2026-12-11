#pragma once

#include <Arduino.h>

// SX1262 settings for receiving RS41 frames.
namespace RadioConfig {
constexpr uint32_t BIT_RATE_BPS = 4800UL;
constexpr uint32_t FDEV_HZ      = 6300UL;

// RS41 sync bytes with the bit order of each byte reversed, which is how the
// SX1262 sees them on air.
constexpr uint8_t SYNC_WORD[8] = {
    0x08, 0x6D, 0x53, 0x88, 0x44, 0x69, 0x48, 0x1F
};

// The radio strips the 8-byte sync header, leaving 312 of the 320 frame bytes.
constexpr size_t CAPTURED_FRAME_BYTES = 312;

// The FIFO is drained in chunks while the frame is still arriving.
constexpr uint32_t DRAIN_INTERVAL_MS  = 300;
constexpr uint32_t CAPTURE_TIMEOUT_MS = 1100;
}
