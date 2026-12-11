#pragma once

#include <Arduino.h>

#include "battery_state.h"
#include "frequency_status.h"
#include "logger_status.h"
#include "network_status.h"
#include "prediction_info.h"

struct FrameCounters {
    uint32_t validFrames = 0;
    uint32_t gpsFrames = 0;
    uint32_t rejectedFrames = 0;
    int8_t peakRssiDbm = -127;
};

struct LocalGpsStatus {
    bool fix = false;
    uint8_t satellites = 0;
    uint32_t charsProcessed = 0;
    uint32_t checksumPassed = 0;
    uint32_t checksumFailed = 0;
};

struct DeviceSettings {
    uint8_t screenBrightnessPercent = 75;
    uint8_t keyboardBrightnessPercent = 0;
    bool autoDimEnabled = false;
    bool touchAvailable = false;
    bool touchEnabled = true;
};

struct WifiEditStatus {
    bool active = false;
    char field[12] = "";
    char mode[4] = "ABC";
    char value[65] = "";
};

// Snapshot of everything the screen and web dashboard show, rebuilt on demand.
struct AppStatus {
    FrameCounters counters;
    bool signalLost = false;
    uint32_t msSinceLastFrame = 0;

    LocalGpsStatus localGps;
    DeviceSettings settings;
    WifiEditStatus wifiEdit;
    bool webServerRunning = false;

    LoggerStatus logger;
    BatteryState battery;
    NetworkStatus network;
    PredictionInfo prediction;
    FrequencyStatus frequency;
};
