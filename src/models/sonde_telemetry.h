#pragma once

#include <Arduino.h>

// Everything decoded from one RS41 frame.
struct SondeTelemetry {
    char serial[9] = {};
    uint16_t frameNumber = 0;
    int8_t rssiDbm = -127;
    uint8_t correctedErrors = 0;

    bool gps1BlockSeen = false;
    bool gps1CrcValid = false;
    bool gps3BlockSeen = false;
    bool gps3CrcValid = false;

    bool gpsTimeValid = false;
    uint16_t gpsWeek = 0;
    uint32_t gpsTowMs = 0;

    double latitude = NAN;
    double longitude = NAN;
    double altitudeMetres = NAN;
    double horizontalSpeedMps = NAN;
    double verticalSpeedMps = NAN;
    double headingDegrees = NAN;

    uint8_t satellites = 0;
    float speedAccuracyMps = NAN;
    float positionDop = NAN;

    // Raw GPS3 block, printed in detailed serial logs when there is no fix.
    uint8_t gps3Raw[25] = {};
    uint8_t gps3RawLength = 0;
};

// The most recent sonde frame the app has accepted.
struct SondeState {
    bool heard = false;
    bool gpsUsable = false;
    SondeTelemetry telemetry;
};
