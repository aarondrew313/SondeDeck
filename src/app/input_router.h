#pragma once

#include <stdint.h>

namespace app {
// Reads keyboard, trackball, touch and serial input and acts on it.
void processInput();
// Forget the last key so the next press is not treated as a held repeat.
void resetKeyRepeat(char assumedHeldKey = 0);
// Ignore touch for a while, e.g. a stale tap left over from leaving web mode.
void suppressTouch(uint32_t durationMs);
}
