#pragma once

#include "../../models/app_status.h"
#include "../../models/navigation_info.h"
#include "../../models/sonde_telemetry.h"
#include "../../models/status_indicators.h"
#include "../page.h"

// Everything a page needs to draw itself.
struct PageContext {
    const SondeState& sonde;
    const NavigationInfo& navigation;
    const AppStatus& status;
    const StatusIndicators& indicators;
    uint8_t homeSelection;
};

// Top bar with page title, status codes and battery; footer with touch buttons.
void drawTopBar(DisplayPage page, const AppStatus& status, const StatusIndicators& indicators);
void drawFooter();

uint16_t indicatorColour(IndicatorLevel level);

void drawHomePage(const PageContext& context);
void drawOverviewPage(const PageContext& context);
void drawSondePage(const PageContext& context);
void drawRecoveryPage(const PageContext& context);
void drawLocalGpsPage(const PageContext& context);
void drawLoggingPage(const PageContext& context);
void drawSettingsPage(const PageContext& context);
void drawFrequencyPage(const PageContext& context);
void drawOnlinePage(const PageContext& context);
void drawHelpPage();
void drawHelpIconsPage();
void drawAboutPage();

// Full-screen modes outside the normal page frame.
void drawSplashBackground();
void drawSplashPrompt(bool visible);
void drawWebModeBackground();
void drawWebModeStatus(bool serverRunning, const char* ipAddress, const char* webStatus);
void drawRejectBody(const char* reason, int8_t rssiDbm);
