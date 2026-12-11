#include "rs41_decoder.h"

#include <math.h>
#include <string.h>

#include "../config/radio_config.h"
#include "../navigation/geo_math.h"
#include "rs41_crc.h"
#include "rs41_fec.h"

namespace {
constexpr size_t FRAME_LENGTH = 320;
constexpr size_t HEADER_LENGTH = 8;

constexpr uint8_t WHITENING_MASK[64] = {
    0x96, 0x83, 0x3E, 0x51, 0xB1, 0x49, 0x08, 0x98,
    0x32, 0x05, 0x59, 0x0E, 0xF9, 0x44, 0xC6, 0x26,
    0x21, 0x60, 0xC2, 0xEA, 0x79, 0x5D, 0x6D, 0xA1,
    0x54, 0x69, 0x47, 0x0C, 0xDC, 0xE8, 0x5C, 0xF1,
    0xF7, 0x76, 0x82, 0x7F, 0x07, 0x99, 0xA2, 0x2C,
    0x93, 0x7C, 0x30, 0x63, 0xF5, 0x10, 0x2E, 0x61,
    0xD0, 0xBC, 0xB4, 0xB6, 0x06, 0xAA, 0xF4, 0x23,
    0x78, 0x6E, 0x3B, 0xAE, 0xBF, 0x7B, 0x4C, 0xC1
};

// The sync header the radio consumed, already de-whitened.
constexpr uint8_t FRAME_HEADER[HEADER_LENGTH] = {
    0x86, 0x35, 0xF4, 0x40, 0x93, 0xDF, 0x1A, 0x60
};

// Byte offsets within the full 320-byte frame.
constexpr size_t POS_FRAME_TYPE   = 0x038;
constexpr size_t POS_STATUS_BLOCK = 0x039;
constexpr size_t POS_FRAME_NUMBER = 0x03B;
constexpr size_t POS_SERIAL       = 0x03D;
constexpr size_t POS_GPS1         = 0x093;
constexpr size_t POS_GPS_WEEK     = 0x095;
constexpr size_t POS_GPS_TOW      = 0x097;
constexpr size_t POS_SAT_LIST     = 0x09B;
constexpr size_t POS_GPS3         = 0x112;
constexpr size_t POS_ECEF_X       = 0x114;
constexpr size_t POS_ECEF_Y       = 0x118;
constexpr size_t POS_ECEF_Z       = 0x11C;
constexpr size_t POS_ECEF_V       = 0x120;
constexpr size_t POS_NUM_SATS     = 0x126;
constexpr size_t POS_SACC         = 0x127;
constexpr size_t POS_PDOP         = 0x128;

constexpr uint8_t STANDARD_FRAME_TYPE = 0x0F;
constexpr uint8_t STATUS_BLOCK_ID     = 0x79;
constexpr uint8_t GPS1_BLOCK_ID       = 0x7C;
constexpr uint8_t GPS3_BLOCK_ID       = 0x7B;
constexpr uint8_t GPS3_BLOCK_LENGTH   = 0x15;

uint16_t readU16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0] | (p[1] << 8));
}

uint32_t readU32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

uint8_t reverseBits(uint8_t value) {
    value = static_cast<uint8_t>(((value & 0xF0) >> 4) | ((value & 0x0F) << 4));
    value = static_cast<uint8_t>(((value & 0xCC) >> 2) | ((value & 0x33) << 2));
    return static_cast<uint8_t>(((value & 0xAA) >> 1) | ((value & 0x55) << 1));
}

// The radio delivers bytes LSB-first and still whitened.
void rebuildFrame(const uint8_t* captured, uint8_t frame[FRAME_LENGTH]) {
    memcpy(frame, FRAME_HEADER, HEADER_LENGTH);

    for (size_t i = HEADER_LENGTH; i < FRAME_LENGTH; ++i) {
        frame[i] = reverseBits(captured[i - HEADER_LENGTH]) ^ WHITENING_MASK[i % 64];
    }
}

bool serialLooksValid(const char* serial) {
    for (int i = 0; i < 8; ++i) {
        const char c = serial[i];
        if (c == '\0') {
            return i > 0;
        }
        if (c < 0x20 || c > 0x7E) {
            return false;
        }
    }
    return true;
}

// Returns true when the STATUS block id and serial number look sane.
bool decodeStatusBlock(const uint8_t* frame, SondeTelemetry& telemetry) {
    telemetry.frameNumber = readU16(frame + POS_FRAME_NUMBER);

    memcpy(telemetry.serial, frame + POS_SERIAL, 8);
    telemetry.serial[8] = '\0';
    for (int i = 7; i >= 0 && telemetry.serial[i] == ' '; --i) {
        telemetry.serial[i] = '\0';
    }

    return frame[POS_STATUS_BLOCK] == STATUS_BLOCK_ID && serialLooksValid(telemetry.serial);
}

// GPS1 holds GPS time and the list of tracked satellites.
void decodeGps1Block(const uint8_t* frame, SondeTelemetry& telemetry) {
    telemetry.gps1BlockSeen = frame[POS_GPS1] == GPS1_BLOCK_ID;
    telemetry.gps1CrcValid = telemetry.gps1BlockSeen &&
                             rs41CheckBlockCrc(frame + POS_GPS1, FRAME_LENGTH - POS_GPS1);

    telemetry.gpsWeek = readU16(frame + POS_GPS_WEEK);
    telemetry.gpsTowMs = readU32(frame + POS_GPS_TOW);
    telemetry.gpsTimeValid = telemetry.gps1CrcValid &&
                             telemetry.gpsWeek > 1000 &&
                             telemetry.gpsTowMs < 604800000UL;

    // Tracked count is only a fallback: GPS3 reports the satellites in the fix.
    uint8_t tracked = 0;
    for (uint8_t i = 0; i < 12; ++i) {
        const uint8_t sv = frame[POS_SAT_LIST + 2 * i];
        if (sv != 0xFF && sv != 0x00) {
            ++tracked;
        }
    }
    telemetry.satellites = tracked;
}

bool positionLooksValid(const SondeTelemetry& t, bool ecefIsZero) {
    return !ecefIsZero &&
           isfinite(t.altitudeMetres) &&
           GeoMath::isValidLatLon(t.latitude, t.longitude) &&
           t.altitudeMetres > -1000.0 &&
           t.altitudeMetres < 80000.0;
}

// GPS3 holds the navigation solution in ECEF. Returns true when the position
// is fit to use.
bool decodeGps3Block(const uint8_t* frame, SondeTelemetry& telemetry) {
    telemetry.gps3BlockSeen = frame[POS_GPS3] == GPS3_BLOCK_ID &&
                              frame[POS_GPS3 + 1] == GPS3_BLOCK_LENGTH;
    telemetry.gps3CrcValid = telemetry.gps3BlockSeen &&
                             rs41CheckBlockCrc(frame + POS_GPS3, FRAME_LENGTH - POS_GPS3);

    telemetry.gps3RawLength = sizeof(telemetry.gps3Raw);
    memcpy(telemetry.gps3Raw, frame + POS_GPS3, telemetry.gps3RawLength);

    const int32_t xCm = static_cast<int32_t>(readU32(frame + POS_ECEF_X));
    const int32_t yCm = static_cast<int32_t>(readU32(frame + POS_ECEF_Y));
    const int32_t zCm = static_cast<int32_t>(readU32(frame + POS_ECEF_Z));
    const bool ecefIsZero = xCm == 0 && yCm == 0 && zCm == 0;

    if (frame[POS_NUM_SATS] != 0xFF) {
        telemetry.satellites = frame[POS_NUM_SATS];
    }
    telemetry.speedAccuracyMps = frame[POS_SACC] / 10.0f;
    telemetry.positionDop = frame[POS_PDOP] / 10.0f;

    GeoMath::ecefToGeodetic(xCm / 100.0, yCm / 100.0, zCm / 100.0,
                            telemetry.latitude, telemetry.longitude, telemetry.altitudeMetres);

    const bool positionPlausible = positionLooksValid(telemetry, ecefIsZero);

    if (positionPlausible) {
        const int16_t vx = static_cast<int16_t>(readU16(frame + POS_ECEF_V + 0));
        const int16_t vy = static_cast<int16_t>(readU16(frame + POS_ECEF_V + 2));
        const int16_t vz = static_cast<int16_t>(readU16(frame + POS_ECEF_V + 4));

        GeoMath::ecefVelocityToLocal(vx / 100.0, vy / 100.0, vz / 100.0,
                                     telemetry.latitude, telemetry.longitude,
                                     telemetry.horizontalSpeedMps,
                                     telemetry.headingDegrees,
                                     telemetry.verticalSpeedMps);
    }

    // A stale position can still look plausible after the sonde loses its fix,
    // so also require a good CRC and enough satellites in the solution.
    return telemetry.gps3CrcValid && telemetry.satellites >= 4 && positionPlausible;
}
}

Rs41DecodeResult decodeRs41Frame(const uint8_t* captured, size_t length, int8_t rssiDbm) {
    Rs41DecodeResult result;
    result.telemetry.rssiDbm = rssiDbm;

    if (captured == nullptr || length != RadioConfig::CAPTURED_FRAME_BYTES) {
        result.status = Rs41DecodeStatus::WrongLength;
        return result;
    }

    uint8_t frame[FRAME_LENGTH];
    rebuildFrame(captured, frame);

    if (frame[POS_FRAME_TYPE] != STANDARD_FRAME_TYPE) {
        result.status = Rs41DecodeStatus::BadFrameType;
        return result;
    }

    const Rs41FecResult fec = rs41CorrectFrame(frame);
    if (!fec.success) {
        result.status = Rs41DecodeStatus::FecFailed;
        return result;
    }
    result.telemetry.correctedErrors = fec.correctedBytes;

    const bool statusValid = decodeStatusBlock(frame, result.telemetry);
    decodeGps1Block(frame, result.telemetry);
    const bool positionValid = decodeGps3Block(frame, result.telemetry);

    if (!statusValid) {
        result.status = Rs41DecodeStatus::BadSerial;
    } else {
        result.status = positionValid ? Rs41DecodeStatus::Valid
                                      : Rs41DecodeStatus::ValidNoGpsFix;
    }
    return result;
}

const char* rs41StatusText(Rs41DecodeStatus status) {
    switch (status) {
        case Rs41DecodeStatus::Valid:         return "valid";
        case Rs41DecodeStatus::ValidNoGpsFix: return "valid frame, no current GPS fix";
        case Rs41DecodeStatus::WrongLength:   return "wrong frame length";
        case Rs41DecodeStatus::BadFrameType:  return "not a standard RS41 frame";
        case Rs41DecodeStatus::FecFailed:     return "Reed-Solomon correction failed";
        case Rs41DecodeStatus::BadSerial:     return "STATUS/serial decode failed";
    }
    return "unknown decoder result";
}
