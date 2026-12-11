#include "screen_refresh.h"

#include "../navigation/recovery_navigation.h"
#include "../power/battery_monitor.h"
#include "../util/text.h"
#include "app_state.h"
#include "devices.h"
#include "wifi_editor.h"

namespace app {
namespace {
constexpr uint32_t SIGNAL_LOST_MS = 10000;
constexpr uint32_t IDLE_REFRESH_MS = 1000;

uint32_t lastRefreshMs = 0;
}

void refreshNavigation() {
    state.navigation = calculateNavigation(localGps, state.sonde);
}

AppStatus buildStatus() {
    AppStatus s;

    s.counters = state.counters;
    if (state.sonde.heard) {
        s.msSinceLastFrame = millis() - state.lastValidFrameMs;
        s.signalLost = s.msSinceLastFrame >= SIGNAL_LOST_MS;
    }

    s.localGps.fix = state.navigation.localFixValid;
    s.localGps.satellites = state.navigation.localSatellites;
    s.localGps.charsProcessed = localGps.charsProcessed();
    s.localGps.checksumPassed = localGps.passedChecksumCount();
    s.localGps.checksumFailed = localGps.failedChecksumCount();

    s.settings.screenBrightnessPercent = backlight.screenPercent();
    s.settings.keyboardBrightnessPercent = backlight.keyboardPercent();
    s.settings.autoDimEnabled = backlight.autoDimEnabled();
    s.settings.touchAvailable = touch.available();
    s.settings.touchEnabled = state.touchEnabled;

    s.wifiEdit.active = wifiEditor.active();
    copyText(s.wifiEdit.field, wifiEditor.fieldName());
    copyText(s.wifiEdit.mode, wifiEditor.modeName());
    copyText(s.wifiEdit.value, wifiEditor.text());

    s.webServerRunning = webDashboard.running();
    s.logger = sdLogger.status();
    s.battery = BatteryMonitor::read();
    s.network = wifi.status();
    s.prediction = prediction.info();
    s.frequency = frequencyManager.status(millis());
    return s;
}

void refreshDisplay(bool force) {
    const uint32_t now = millis();
    if (!force && now - lastRefreshMs < IDLE_REFRESH_MS) {
        return;
    }
    lastRefreshMs = now;

    refreshNavigation();
    display.showPage(state.page, state.sonde, state.navigation, buildStatus(), state.homeSelection);
}

void forceDisplayRefresh() {
    refreshDisplay(true);
}
}
