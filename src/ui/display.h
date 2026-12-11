#pragma once

#include <Arduino.h>

#include "../models/app_status.h"
#include "../models/navigation_info.h"
#include "../models/sonde_telemetry.h"
#include "page.h"

// Owns the TFT and backlight, and knows which screen is showing so that
// switching screens redraws everything while staying on one only updates
// what changed.
class SondeDisplay {
public:
    bool begin();
    void setBrightnessPercent(uint8_t percent);

    // Blanks the panel and forgets all screen state.
    void resetScreen();

    void showSplash(bool promptVisible);
    void showPage(DisplayPage page, const SondeState& sonde, const NavigationInfo& navigation,
                  const AppStatus& status, uint8_t homeSelection);
    void showWebMode(const AppStatus& status, const char* ipAddress, const char* webStatus);
    void showDecodeFailure(const char* reason, int8_t rssiDbm, const AppStatus& status);

private:
    enum class Screen { None, Splash, Page, WebMode, Reject };

    // The Overview page has three layouts; changing between them forces a
    // full redraw so stale lines from the old layout cannot linger.
    enum class OverviewLayout { Unknown, WaitingForSonde, SondeNoGps, SondeGps };

    bool ready_ = false;
    Screen screen_ = Screen::None;
    DisplayPage page_ = DisplayPage::Home;
    OverviewLayout overviewLayout_ = OverviewLayout::Unknown;
};
