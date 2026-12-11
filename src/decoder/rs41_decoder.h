#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../models/sonde_telemetry.h"

enum class Rs41DecodeStatus {
    Valid,
    ValidNoGpsFix,
    WrongLength,
    BadFrameType,
    FecFailed,
    BadSerial
};

struct Rs41DecodeResult {
    Rs41DecodeStatus status = Rs41DecodeStatus::WrongLength;
    SondeTelemetry telemetry;

    // True for both Valid and ValidNoGpsFix.
    bool frameAccepted() const {
        return status == Rs41DecodeStatus::Valid ||
               status == Rs41DecodeStatus::ValidNoGpsFix;
    }
};

// Turns the 312 bytes captured by the radio into telemetry.
Rs41DecodeResult decodeRs41Frame(const uint8_t* captured, size_t length, int8_t rssiDbm);

const char* rs41StatusText(Rs41DecodeStatus status);
