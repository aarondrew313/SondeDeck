#pragma once

#include <stdint.h>

struct Rs41FecResult {
    bool success = false;
    uint8_t correctedBytes = 0;
};

// Reed-Solomon corrects a de-whitened 320-byte frame in place.
Rs41FecResult rs41CorrectFrame(uint8_t frame[320]);
