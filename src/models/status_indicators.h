#pragma once

#include <Arduino.h>

#include "app_status.h"

// The short status codes shown in the top bar, as Home tile dots and as the
// web dashboard pills. Computed in one place so all three always agree.
enum class IndicatorLevel : uint8_t {
    None,     // no indicator (Settings tile)
    Good,     // green
    Partial,  // amber
    Missing   // red
};

struct Indicator {
    char code[5] = "";
    IndicatorLevel level = IndicatorLevel::None;
};

struct StatusIndicators {
    Indicator localGps;   // G12 / G.. / G--
    Indicator sonde;      // S+ / S? / S--
    Indicator recovery;   // R+ / R? / R--
    Indicator logging;    // LOG / SD / SD!
    Indicator frequency;  // LCK / SCN / F--
    Indicator online;     // ONL / W.. / W--
    IndicatorLevel overview = IndicatorLevel::None;  // dot only
};

StatusIndicators computeStatusIndicators(const AppStatus& status);

// Valid frames are arriving now (not just heard at some point).
bool sondeFrameLive(const AppStatus& status);

// "ok", "warn", "bad" or "none", for the web dashboard CSS classes.
const char* indicatorLevelName(IndicatorLevel level);
