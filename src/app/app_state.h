#pragma once

#include <Arduino.h>

#include "../models/app_status.h"
#include "../models/navigation_info.h"
#include "../models/sonde_telemetry.h"
#include "../ui/page.h"

namespace app {

// Mutable state shared between the app modules.
struct AppState {
    DisplayPage page = DisplayPage::Home;
    DisplayPage pageBeforeHelp = DisplayPage::Home;
    uint8_t homeSelection = 0;

    SondeState sonde;
    NavigationInfo navigation;
    FrameCounters counters;
    uint32_t lastValidFrameMs = 0;

    uint32_t lastUserActivityMs = 0;
    bool touchEnabled = true;
    bool webMode = false;
};

extern AppState state;

}
