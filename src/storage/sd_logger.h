#pragma once

#include <Arduino.h>

#include "../models/battery_state.h"
#include "../models/logger_status.h"
#include "../models/navigation_info.h"
#include "../models/sonde_telemetry.h"

// Writes decoded frames to the SD card:
//   /logs/index.csv              one line each time a new sonde is first seen
//   /logs/latest.csv             every frame from every sonde
//   /logs/last_seen.txt          the most recent frame, rewritten each time
//   /logs/sondes/<serial>/       track.csv and summary.txt per sonde
class SdLogger {
public:
    bool begin();

    bool toggleEnabled();
    void resetSessionCounter();

    bool logFrame(const SondeState& sonde, const NavigationInfo& navigation,
                  const BatteryState& battery, uint32_t timestampMs);

    LoggerStatus status() const;

private:
    struct Frame {
        const char* serial;
        const SondeState& sonde;
        const NavigationInfo& navigation;
        const BatteryState& battery;
        uint32_t timestampMs;
    };

    bool ensureReady();
    bool createBaseDirectories();
    bool appendTrackRow(const char* path, const Frame& frame);
    bool writeSummary(const char* path, const Frame& frame);
    bool writeLastSeen(const Frame& frame);
    void appendIndexEntry(const char* serial, const char* trackPath, const char* summaryPath,
                          uint32_t timestampMs);
    bool fail(const char* message);

    bool available_ = false;
    bool enabled_ = false;
    bool directoriesReady_ = false;
    bool lastWriteOk_ = false;

    uint32_t framesLogged_ = 0;
    uint32_t activeSondeFrames_ = 0;
    uint32_t activeSondeFirstSeenMs_ = 0;

    char activeSerial_[12] = "";
    char activePath_[64] = "";
    char lastError_[80] = "";
};
