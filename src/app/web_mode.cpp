#include "web_mode.h"

#include "app_state.h"
#include "backlight_control.h"
#include "devices.h"
#include "input_router.h"
#include "page_navigation.h"
#include "screen_refresh.h"
#include "tuning.h"

namespace app {
namespace {
constexpr uint32_t SNAPSHOT_INTERVAL_MS = 1000;
// A tap on the Web button can still be pending in the touch controller when
// web mode ends; ignore touch briefly so it cannot re-enter straight away.
constexpr uint32_t TOUCH_SUPPRESS_AFTER_EXIT_MS = 900;

uint32_t lastSnapshotMs = 0;

void showWebScreen() {
    display.showWebMode(buildStatus(), webDashboard.ipAddress(), webDashboard.statusText());
}

void retuneToCurrent() {
    tuneTo(frequencyManager.currentFrequencyHz());
}

void applyCommand(const WebCommand& command) {
    switch (command.type) {
        case WebCommandType::None:
            break;
        case WebCommandType::ToggleLogging:
            sdLogger.toggleEnabled();
            break;
        case WebCommandType::ToggleScan:
            frequencyManager.toggleScan();
            retuneToCurrent();
            break;
        case WebCommandType::PreviousFrequency:
            tuneTo(frequencyManager.selectPreviousPreset());
            break;
        case WebCommandType::NextFrequency:
            tuneTo(frequencyManager.selectNextPreset());
            break;
        case WebCommandType::ToggleFrequencySource:
            frequencyManager.toggleSourceMode();
            retuneToCurrent();
            break;
        case WebCommandType::UsePresets:
        case WebCommandType::UseManualFrequency:
            frequencyManager.setPresetMode(command.type == WebCommandType::UsePresets);
            retuneToCurrent();
            break;
        case WebCommandType::SetCountry:
            if (frequencyManager.setCountry(command.text)) {
                retuneToCurrent();
            }
            break;
        case WebCommandType::SetManualFrequency:
            frequencyManager.setManualFrequencyHz(command.frequencyHz);
            retuneToCurrent();
            break;
        case WebCommandType::CycleScreenBrightness:
            backlight.cycleScreen();
            applyBacklight();
            break;
        case WebCommandType::CycleKeyboardBrightness:
            backlight.cycleKeyboard();
            applyBacklight();
            break;
        case WebCommandType::ToggleAutoDim:
            backlight.toggleAutoDim();
            applyBacklight();
            break;
        case WebCommandType::ToggleTouch:
            state.touchEnabled = !state.touchEnabled;
            break;
        case WebCommandType::ResetCounters:
            state.counters = FrameCounters();
            sdLogger.resetSessionCounter();
            break;
        case WebCommandType::SetWifi:
            wifi.setCredentials(command.text, command.text2);
            break;
    }
}

void applyWebCommands() {
    WebCommand command;
    bool applied = false;

    while (webDashboard.takeCommand(command)) {
        applyCommand(command);
        applied = true;
    }

    if (applied) {
        refreshWebSnapshot(true);
    }
}

// Follow Wi-Fi: the server can only run while connected.
void syncServerWithWifi() {
    if (webDashboard.running() && !wifi.connected()) {
        webDashboard.stop();
        showWebScreen();
    } else if (!webDashboard.running() && wifi.connected()) {
        webDashboard.begin();
        showWebScreen();
    }
}
}

void enterWebMode() {
    closeHelp();
    state.webMode = true;
    backlight.setDimmed(false);
    applyBacklight();

    // Starts now if Wi-Fi is up; otherwise updateWebMode() keeps trying.
    webDashboard.begin();
    refreshWebSnapshot(true);

    display.resetScreen();
    showWebScreen();
}

void exitWebMode() {
    webDashboard.stop();
    state.webMode = false;

    suppressTouch(TOUCH_SUPPRESS_AFTER_EXIT_MS);
    // The Space that ended web mode may still read as held.
    resetKeyRepeat(' ');

    openHome();
    forceDisplayRefresh();
}

void processWebModeInput() {
    if (keyboard.readKey() == ' ') {
        exitWebMode();
        return;
    }

    while (Serial.available() > 0) {
        if (Serial.read() == ' ') {
            exitWebMode();
            return;
        }
    }
}

void updateWebMode() {
    syncServerWithWifi();
    refreshWebSnapshot(false);
    webDashboard.handleClient();
    applyWebCommands();
}

void refreshWebSnapshot(bool force) {
    const uint32_t now = millis();
    if (!force && now - lastSnapshotMs < SNAPSHOT_INTERVAL_MS) {
        return;
    }
    lastSnapshotMs = now;

    refreshNavigation();
    webDashboard.updateSnapshot(state.sonde, state.navigation, buildStatus());
}

}
