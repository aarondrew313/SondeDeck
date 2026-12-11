#pragma once

#include <Arduino.h>

struct PredictionInfo {
    bool configured = true;
    bool available = false;
    bool landed = false;

    double latitude = NAN;
    double longitude = NAN;

    // Range/bearing from the local GPS to the predicted landing point.
    bool targetNavValid = false;
    double targetRangeMetres = NAN;
    double targetBearingDegrees = NAN;

    char source[32] = "SondeHub";
    char predictionTime[32] = "";
    char status[80] = "";
};
