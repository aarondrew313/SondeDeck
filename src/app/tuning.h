#pragma once

#include <Arduino.h>

namespace app {
// Retunes the radio and logs the new frequency.
void tuneTo(uint32_t frequencyHz);
// Retune after a user action, then redraw so the new frequency shows at once.
void applyFrequencyChange(uint32_t frequencyHz);
// Steps the scanner on once it has dwelt long enough on one frequency.
void updateScan();
}
