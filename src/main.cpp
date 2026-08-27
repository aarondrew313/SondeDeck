#include <Arduino.h>
#include "config/version.h"
#include <ctype.h>

#include "decoder/rs41_decoder.h"
#include "gps/local_gps.h"
#include "input/keyboard.h"
#include "input/trackball.h"
#include "input/touch.h"
#include "navigation/chase_math.h"
#include "network/sonde_wifi.h"
#include "network/web_dashboard.h"
#include "power/battery_monitor.h"
#include "power/power_settings.h"
#include "prediction/online_prediction.h"
#include "radio/sx1262_receiver.h"
#include "radio/frequency_manager.h"
#include "storage/sd_logger.h"
#include "ui/display.h"
#include "ui/page_id.h"

namespace {
constexpr uint32_t SIGNAL_LOST_MS = 10000;
constexpr uint32_t IDLE_DISPLAY_REFRESH_MS = 1000;
constexpr uint32_t TOUCH_ACTION_DEBOUNCE_MS = 350;
constexpr uint32_t BRIGHTNESS_ACTION_DEBOUNCE_MS = 250;
constexpr uint32_t WEB_SNAPSHOT_REFRESH_MS = 1000;

// Runtime serial output is now release-style by default. Set the verbose
// flags to true only when debugging decoder/GPS/radio internals.
constexpr bool SERIAL_FRAME_SUMMARY = true;
constexpr bool SERIAL_VERBOSE_FRAMES = false;
constexpr bool SERIAL_DECODE_REJECTS = false;
constexpr bool SERIAL_PREDICTION_UPDATES = false;

Sx1262Receiver receiver;
Rs41Decoder decoder;
SondeDisplay display;
TDeckKeyboard keyboard;
TrackballInput trackball;
TouchInput touchInput;
LocalGps localGps;
SdLogger sdLogger;
PowerSettings powerSettings;
SondeWifi sondeWifi;
WebDashboard webDashboard;
OnlinePredictionClient onlinePrediction;
FrequencyManager frequencyManager;

DisplayPage activePage = DisplayPage::Home;
DisplayPage pageBeforeHelp = DisplayPage::Home;

SondeTelemetry lastTelemetry;
NavigationInfo lastNavigation;
bool hasLastTelemetry = false;
bool lastGpsUsable = false;

uint32_t validFrames = 0;
uint32_t gpsFrames = 0;
uint32_t rejectedFrames = 0;
uint32_t lastValidFrameMs = 0;
uint32_t lastDisplayRefreshMs = 0;
uint32_t lastUserActivityMs = 0;
char lastKeyboardKey = 0;
uint8_t homeSelection = 0;
bool touchEnabled = true;
bool webModeEnabled = false;
uint32_t lastTouchActionMs = 0;
uint32_t lastBrightnessActionMs = 0;
uint32_t lastWebSnapshotMs = 0;
uint32_t suppressTouchUntilMs = 0;

enum class WifiEditField {
    None,
    Ssid,
    Password
};

WifiEditField wifiEditField = WifiEditField::None;

// 0 = ABC, 1 = 123, 2 = SYM.
// The physical 0/mic key does not currently report through the keyboard
// library, so 0 is provided on the fallback 123 layer.
uint8_t wifiEditMode = 0;
char wifiEditBuffer[65] = {};

int8_t peakRssiDbm = -127;

bool helpOpen();
void refreshDisplay(bool force);
void applyPowerOutputs();
void markUserActivity();
void forceDisplayRefresh();
void tuneReceiverTo(uint32_t frequencyHz);
void updateFrequencyScan();
void applyFrequencyChange(uint32_t frequencyHz);
void applyWebCommand();
void openHome();
void moveHomeSelection(int8_t delta);
void selectHomeTile(uint8_t index);
void handleTouchEvent(const TouchEvent& event);
void handleHelpButtonTouch();
void enterWebMode();
void exitWebMode();
void processWebModeInput();
void refreshWebDashboardSnapshot(bool force);
void updateWebMode();
AppStatus buildStatus();

void waitForSplashContinue() {
    display.showSplash(true);

    while (true) {
        localGps.update();

        if (keyboard.continuePressed()) {
            return;
        }

        while (Serial.available() > 0) {
            const char c = static_cast<char>(Serial.read());
            if (c == ' ' || c == '\r' || c == '\n') {
                return;
            }
        }

        delay(20);
    }
}

uint8_t keyboardPercentToRaw(uint8_t percent) {
    if (percent > 100) {
        percent = 100;
    }

    return static_cast<uint8_t>((180U * percent) / 100U);
}

void waitForKeyboardRelease() {
    // The T-Deck keyboard MCU can still report SPACE for a short moment after
    // the splash has been dismissed. Without this, the first loop pass can
    // interpret the same SPACE press as "open help", causing stale-looking
    // overlay until the screen is refreshed.
    uint32_t quietSince = millis();

    while (millis() - quietSince < 300) {
        localGps.update();

        const char key = keyboard.readKey();

        if (key != 0) {
            quietSince = millis();
        }

        while (Serial.available() > 0) {
            Serial.read();
            quietSince = millis();
        }

        delay(20);
    }
}

void applyPowerOutputs() {
    display.setBrightnessPercent(powerSettings.effectiveScreenBrightnessPercent());

    if (webModeEnabled) {
        keyboard.setBacklight(0);
        return;
    }

    if (helpOpen()) {
        keyboard.setBacklight(keyboardPercentToRaw(powerSettings.helpKeyboardBrightness()));
    } else if (powerSettings.displayDimmed()) {
        keyboard.setBacklight(0);
    } else {
        keyboard.setBacklight(keyboardPercentToRaw(powerSettings.keyboardBrightness()));
    }
}

void markUserActivity() {
    lastUserActivityMs = millis();

    if (powerSettings.setDisplayDimmed(false)) {
        applyPowerOutputs();
    }
}

void forceDisplayRefresh() {
    lastDisplayRefreshMs = 0;
    refreshDisplay(true);
}

void tuneReceiverTo(uint32_t frequencyHz) {
    if (receiver.setFrequencyHz(frequencyHz)) {
        frequencyManager.noteTuned(millis());

        const FrequencyStatus status = frequencyManager.status(millis());
        Serial.printf(
            "Frequency selected: %.3f MHz  %s %s %s\n",
            frequencyHz / 1000000.0,
            status.currentCountry,
            status.currentSiteName,
            status.currentSiteCode
        );
    } else {
        Serial.printf(
            "Frequency change failed: %.3f MHz\n",
            frequencyHz / 1000000.0
        );
    }
}

void applyFrequencyChange(uint32_t frequencyHz) {
    tuneReceiverTo(frequencyHz);

    if (!webModeEnabled) {
        // Do not hard-reset the whole TFT for every frequency/country/preset
        // step. The Frequency, Settings and Overview fields update in place.
        forceDisplayRefresh();
    }
}

void updateFrequencyScan() {
    const uint32_t now = millis();

    if (!frequencyManager.shouldAdvanceScan(receiver.isSearching(), now)) {
        return;
    }

    const uint32_t nextFrequency = frequencyManager.advanceScan(now);
    tuneReceiverTo(nextFrequency);
}


DisplayPage pageForHomeTile(uint8_t index) {
    switch (index) {
        case 0:
            return DisplayPage::Overview;
        case 1:
            return DisplayPage::Sonde;
        case 2:
            return DisplayPage::Navigation;
        case 3:
            return DisplayPage::LocalGps;
        case 4:
            return DisplayPage::Logging;
        case 5:
            return DisplayPage::Power;
        case 6:
            return DisplayPage::Frequency;
        case 7:
            return DisplayPage::Online;
        default:
            return DisplayPage::Overview;
    }
}

int8_t homeTileForPage(DisplayPage page) {
    switch (page) {
        case DisplayPage::Overview:
            return 0;
        case DisplayPage::Sonde:
            return 1;
        case DisplayPage::Navigation:
            return 2;
        case DisplayPage::LocalGps:
            return 3;
        case DisplayPage::Logging:
            return 4;
        case DisplayPage::Power:
            return 5;
        case DisplayPage::Frequency:
            return 6;
        case DisplayPage::Online:
            return 7;
        default:
            return -1;
    }
}

int8_t homeTileFromTouch(int16_t x, int16_t y) {
    constexpr int16_t tileW = 74;
    constexpr int16_t tileH = 70;
    constexpr int16_t startX = 6;
    constexpr int16_t startY = 38;
    constexpr int16_t gapX = 5;
    constexpr int16_t gapY = 9;

    if (x < startX || y < startY) {
        return -1;
    }

    for (uint8_t index = 0; index < 8; ++index) {
        const uint8_t col = index % 4;
        const uint8_t row = index / 4;
        const int16_t tileX = startX + col * (tileW + gapX);
        const int16_t tileY = startY + row * (tileH + gapY);

        if (x >= tileX && x < tileX + tileW &&
            y >= tileY && y < tileY + tileH) {
            return index;
        }
    }

    return -1;
}

bool touchInWebButton(const TouchEvent& event) {
    return event.x >= 0 && event.x < 72 &&
           event.y >= 215 && event.y <= 239;
}

bool touchInHomeButton(const TouchEvent& event) {
    return event.x >= 118 && event.x < 202 &&
           event.y >= 215 && event.y <= 239;
}

bool touchInHelpButton(const TouchEvent& event) {
    return event.x >= 248 && event.x <= 319 &&
           event.y >= 215 && event.y <= 239;
}

bool helpOpen() {
    return activePage == DisplayPage::Help ||
           activePage == DisplayPage::HelpStatus ||
           activePage == DisplayPage::About;
}

bool aboutOpen() {
    return activePage == DisplayPage::About;
}

void openHelp() {
    if (!helpOpen()) {
        pageBeforeHelp = activePage;
    }

    activePage = DisplayPage::Help;
    applyPowerOutputs();
}

void advanceHelpCycle() {
    if (activePage == DisplayPage::Help) {
        activePage = DisplayPage::HelpStatus;
    } else if (activePage == DisplayPage::HelpStatus) {
        activePage = DisplayPage::About;
    } else if (activePage == DisplayPage::About) {
        activePage = pageBeforeHelp;
    } else {
        pageBeforeHelp = activePage;
        activePage = DisplayPage::Help;
    }

    applyPowerOutputs();
}

void handleHelpButtonTouch() {
    if (activePage == DisplayPage::Help) {
        activePage = DisplayPage::HelpStatus;
    } else if (activePage == DisplayPage::HelpStatus) {
        activePage = DisplayPage::About;
    } else if (activePage == DisplayPage::About) {
        activePage = DisplayPage::Help;
    } else {
        pageBeforeHelp = activePage;
        activePage = DisplayPage::Help;
    }

    applyPowerOutputs();
}

void closeHelp() {
    if (helpOpen()) {
        activePage = pageBeforeHelp;
    }

    applyPowerOutputs();
}

void resetCounters() {
    validFrames = 0;
    gpsFrames = 0;
    rejectedFrames = 0;
    peakRssiDbm = -127;
    sdLogger.resetSessionCounter();
}

void goToPage(DisplayPage page) {
    activePage = page;

    const int8_t tile = homeTileForPage(page);
    if (tile >= 0) {
        homeSelection = static_cast<uint8_t>(tile);
    }

    if (!helpOpen()) {
        applyPowerOutputs();
    }
}

void openHome() {
    activePage = DisplayPage::Home;
    applyPowerOutputs();
}

void moveHomeSelection(int8_t delta) {
    int8_t next = static_cast<int8_t>(homeSelection) + delta;

    if (next < 0) {
        next = 7;
    } else if (next > 7) {
        next = 0;
    }

    homeSelection = static_cast<uint8_t>(next);
}

void selectHomeTile(uint8_t index) {
    if (index > 7) {
        index = 0;
    }

    homeSelection = index;
    goToPage(pageForHomeTile(index));
}

bool wifiEditActive() {
    return wifiEditField != WifiEditField::None;
}

void beginWifiEdit(WifiEditField field) {
    closeHelp();
    activePage = DisplayPage::Online;
    wifiEditField = field;
    wifiEditMode = 0;

    if (field == WifiEditField::Ssid) {
        strncpy(wifiEditBuffer, sondeWifi.ssid(), sizeof(wifiEditBuffer) - 1);
    } else if (field == WifiEditField::Password) {
        strncpy(wifiEditBuffer, sondeWifi.password(), sizeof(wifiEditBuffer) - 1);
    } else {
        wifiEditBuffer[0] = '\0';
    }

    wifiEditBuffer[sizeof(wifiEditBuffer) - 1] = '\0';
    lastKeyboardKey = 0;
    display.resetScreen();
    forceDisplayRefresh();
}

void cancelWifiEdit() {
    wifiEditField = WifiEditField::None;
    wifiEditMode = 0;
    wifiEditBuffer[0] = '\0';
    lastKeyboardKey = 0;
    display.resetScreen();
    forceDisplayRefresh();
}

void saveWifiEdit() {
    if (wifiEditField == WifiEditField::Ssid) {
        sondeWifi.setCredentials(wifiEditBuffer, sondeWifi.password());
    } else if (wifiEditField == WifiEditField::Password) {
        sondeWifi.setCredentials(sondeWifi.ssid(), wifiEditBuffer);
    }

    wifiEditField = WifiEditField::None;
    wifiEditMode = 0;
    wifiEditBuffer[0] = '\0';
    lastKeyboardKey = 0;
    display.resetScreen();
    forceDisplayRefresh();
}

char wifiNumberLayerChar(char key) {
    const char upper = static_cast<char>(toupper(static_cast<unsigned char>(key)));

    // 123 layer. The printed hardware number key for 0 does not currently
    // report through the keyboard library, so Q/P are fallback 0 keys.
    switch (upper) {
        case 'W': return '1';
        case 'E': return '2';
        case 'R': return '3';

        case 'S': return '4';
        case 'D': return '5';
        case 'F': return '6';

        case 'Z': return '7';
        case 'X': return '8';
        case 'C': return '9';

        case 'Q':
        case 'P':
            return '0';

        case '0': return '0';
        case '1': return '1';
        case '2': return '2';
        case '3': return '3';
        case '4': return '4';
        case '5': return '5';
        case '6': return '6';
        case '7': return '7';
        case '8': return '8';
        case '9': return '9';

        default:
            return 0;
    }
}

char wifiSymbolLayerChar(char key) {
    const char upper = static_cast<char>(toupper(static_cast<unsigned char>(key)));

    // SYM layer matched to the printed non-number legends.
    switch (upper) {
        case 'Q': return '#';
        case 'T': return '(';
        case 'Y': return ')';
        case 'U': return '-';
        case 'I': return '\'';
        case 'O': return '"';
        case 'P': return '@';

        case 'A': return '*';
        case 'G': return '/';
        case 'H': return '_';
        case 'J': return ';';
        case 'K': return ':';

        case 'V': return '?';
        case 'B': return '!';
        case 'N': return ',';
        case 'M': return '$';

        case '#':
        case '(':
        case ')':
        case '-':
        case '\'':
        case '"':
        case '@':
        case '*':
        case '/':
        case '_':
        case ';':
        case ':':
        case '?':
        case '!':
        case ',':
        case '$':
            return key;

        default:
            return 0;
    }
}

void appendWifiEditChar(char key) {
    const size_t length = strlen(wifiEditBuffer);

    if (length >= sizeof(wifiEditBuffer) - 1) {
        return;
    }

    wifiEditBuffer[length] = key;
    wifiEditBuffer[length + 1] = '\0';
    forceDisplayRefresh();
}

void handleWifiEditKey(char key) {
    if (!wifiEditActive()) {
        return;
    }

    if (key == '\r' || key == '\n') {
        saveWifiEdit();
        return;
    }

    if (key == ' ') {
        wifiEditMode = static_cast<uint8_t>((wifiEditMode + 1) % 3);
        forceDisplayRefresh();
        return;
    }

    if (key == 8 || key == 127) {
        const size_t length = strlen(wifiEditBuffer);

        if (length > 0) {
            wifiEditBuffer[length - 1] = '\0';
            forceDisplayRefresh();
        }

        return;
    }

    if (wifiEditMode == 1) {
        const char mapped = wifiNumberLayerChar(key);

        if (mapped != 0) {
            appendWifiEditChar(mapped);
        }

        return;
    }

    if (wifiEditMode == 2) {
        const char mapped = wifiSymbolLayerChar(key);

        if (mapped != 0) {
            appendWifiEditChar(mapped);
        }

        return;
    }

    if (key >= 32 && key <= 126) {
        appendWifiEditChar(key);
    }
}

void enterWebMode() {
    closeHelp();
    webModeEnabled = true;
    activePage = DisplayPage::Power;
    powerSettings.setDisplayDimmed(false);
    applyPowerOutputs();

    // Start immediately if Wi-Fi is already connected; otherwise the web-mode
    // loop will keep trying while SondeWifi updates.
    webDashboard.begin();
    lastWebSnapshotMs = 0;
    refreshWebDashboardSnapshot(true);

    display.resetScreen();
    display.showWebMode(
        buildStatus(),
        webDashboard.ipAddress(),
        webDashboard.statusText()
    );
}

void exitWebMode() {
    webDashboard.stop();
    webModeEnabled = false;

    // If Web Mode was entered by touching the Web button, the touch controller
    // can still have that old tap pending because touch input is ignored during
    // Web Mode. Suppress touch briefly so exiting with Space cannot immediately
    // re-enter Web Mode from the stale tap.
    suppressTouchUntilMs = millis() + 900;
    lastTouchActionMs = millis();
    lastKeyboardKey = ' ';

    openHome();
    applyPowerOutputs();
    forceDisplayRefresh();
}

void processWebModeInput() {
    // Web Mode is deliberately read-only and ignores touch, trackball, and all
    // keyboard input except SPACE. This avoids accidental control while the
    // T-Deck is being used as a remote receiver/display source.
    const char key = keyboard.readKey();

    if (key == ' ') {
        exitWebMode();
        return;
    }

    while (Serial.available() > 0) {
        const char c = static_cast<char>(Serial.read());
        if (c == ' ') {
            exitWebMode();
            return;
        }
    }
}

void refreshWebDashboardSnapshot(bool force) {
    const uint32_t now = millis();

    if (!force && now - lastWebSnapshotMs < WEB_SNAPSHOT_REFRESH_MS) {
        return;
    }

    lastWebSnapshotMs = now;

    if (hasLastTelemetry) {
        lastNavigation =
            calculateNavigation(localGps, lastTelemetry, lastGpsUsable);
    } else {
        SondeTelemetry blank;
        lastNavigation =
            calculateNavigation(localGps, blank, false);
    }

    const AppStatus status = buildStatus();

    webDashboard.updateSnapshot(
        hasLastTelemetry ? &lastTelemetry : nullptr,
        hasLastTelemetry,
        lastGpsUsable,
        lastNavigation,
        status
    );
}

void updateWebMode() {
    // Keep Wi-Fi, decoder, GPS, logging, prediction, and web serving active,
    // but stop normal TFT UI updates while Web Mode is enabled.
    if (webDashboard.running() && !sondeWifi.connected()) {
        webDashboard.stop();
        display.showWebMode(
            buildStatus(),
            webDashboard.ipAddress(),
            webDashboard.statusText()
        );
    }

    if (!webDashboard.running() && sondeWifi.connected()) {
        webDashboard.begin();
        display.showWebMode(
            buildStatus(),
            webDashboard.ipAddress(),
            webDashboard.statusText()
        );
    }

    refreshWebDashboardSnapshot(false);
    webDashboard.handleClient();
    applyWebCommand();
    processWebModeInput();
}

void applyWebCommand() {
    WebCommand command;
    bool handledCommand = false;

    while (webDashboard.consumeCommand(command)) {
        handledCommand = true;

        switch (command.type) {
            case WebCommandType::None:
                break;

            case WebCommandType::ToggleLogging:
                sdLogger.toggleEnabled();
                break;

            case WebCommandType::ToggleScan:
                frequencyManager.toggleScan();
                tuneReceiverTo(frequencyManager.currentFrequencyHz());
                break;

            case WebCommandType::PreviousFrequency:
                tuneReceiverTo(frequencyManager.selectPreviousPreset());
                break;

            case WebCommandType::NextFrequency:
                tuneReceiverTo(frequencyManager.selectNextPreset());
                break;

            case WebCommandType::ToggleFrequencySource:
                frequencyManager.toggleSourceMode();
                tuneReceiverTo(frequencyManager.currentFrequencyHz());
                break;

            case WebCommandType::SetFrequencyPresetMode:
                frequencyManager.setPresetMode(true);
                tuneReceiverTo(frequencyManager.currentFrequencyHz());
                break;

            case WebCommandType::SetFrequencyManualMode:
                frequencyManager.setPresetMode(false);
                tuneReceiverTo(frequencyManager.currentFrequencyHz());
                break;

            case WebCommandType::SetCountry:
                if (frequencyManager.setCountry(command.text)) {
                    tuneReceiverTo(frequencyManager.currentFrequencyHz());
                }
                break;

            case WebCommandType::SetManualFrequencyHz:
                frequencyManager.setManualFrequencyHz(command.value);
                tuneReceiverTo(frequencyManager.currentFrequencyHz());
                break;

            case WebCommandType::CycleScreenBrightness:
                powerSettings.cycleScreenBrightness();
                applyPowerOutputs();
                break;

            case WebCommandType::CycleKeyboardBrightness:
                powerSettings.cycleKeyboardBrightness();
                applyPowerOutputs();
                break;

            case WebCommandType::ToggleDimming:
                powerSettings.toggleDimmingEnabled();
                applyPowerOutputs();
                break;

            case WebCommandType::ToggleTouch:
                touchEnabled = !touchEnabled;
                break;

            case WebCommandType::ResetCounters:
                resetCounters();
                break;

            case WebCommandType::SetWifi:
                sondeWifi.setCredentials(command.text, command.text2);
                break;
        }
    }

    if (handledCommand) {
        refreshWebDashboardSnapshot(true);
    }
}

void handleKey(char key) {
    if (key == 0) {
        return;
    }

    markUserActivity();

    if (wifiEditActive()) {
        handleWifiEditKey(key);
        return;
    }

    if (key == ' ') {
        advanceHelpCycle();
        forceDisplayRefresh();
        return;
    }

    if ((key == '\r' || key == '\n') && activePage == DisplayPage::Home) {
        selectHomeTile(homeSelection);
        forceDisplayRefresh();
        return;
    }

    if (key == 0x1B) {
        closeHelp();
        openHome();
        forceDisplayRefresh();
        return;
    }

    const char upper = static_cast<char>(toupper(static_cast<unsigned char>(key)));

    switch (upper) {
        // Direct page keys across the physical QWERTY top row.
        case 'Q':
            closeHelp();
            goToPage(DisplayPage::Overview);
            break;

        case 'W':
            closeHelp();
            goToPage(DisplayPage::Sonde);
            break;

        case 'E':
            closeHelp();
            goToPage(DisplayPage::Navigation);
            break;

        case 'R':
            closeHelp();
            goToPage(DisplayPage::LocalGps);
            break;

        case 'T':
            closeHelp();
            goToPage(DisplayPage::Logging);
            break;

        case 'Y':
            closeHelp();
            goToPage(DisplayPage::Power);
            break;

        case 'F':
            closeHelp();
            goToPage(DisplayPage::Frequency);
            break;

        case 'O':
            closeHelp();
            goToPage(DisplayPage::Online);
            break;

        case 'H':
            closeHelp();
            openHome();
            break;

        case 'N':
            if (activePage == DisplayPage::Online && !helpOpen()) {
                beginWifiEdit(WifiEditField::Ssid);
                return;
            }
            break;

        case 'C':
            if (activePage == DisplayPage::Online && !helpOpen()) {
                beginWifiEdit(WifiEditField::Password);
                return;
            }
            break;

        case 'G':
            if (activePage == DisplayPage::Power && !helpOpen()) {
                frequencyManager.selectNextCountry();
                applyFrequencyChange(frequencyManager.currentFrequencyHz());
                return;
            }
            break;

        case 'V':
            if ((activePage == DisplayPage::Frequency || activePage == DisplayPage::Power) &&
                !helpOpen()) {
                frequencyManager.toggleSourceMode();
                applyFrequencyChange(frequencyManager.currentFrequencyHz());
                return;
            }
            break;

        // Actions.
        case 'B': {
            const uint32_t now = millis();

            if (now - lastBrightnessActionMs >= BRIGHTNESS_ACTION_DEBOUNCE_MS) {
                lastBrightnessActionMs = now;
                powerSettings.cycleScreenBrightness();
                applyPowerOutputs();
            }

            break;
        }

        case 'K':
            powerSettings.cycleKeyboardBrightness();
            applyPowerOutputs();
            break;

        case 'P':
            powerSettings.toggleDimmingEnabled();
            applyPowerOutputs();
            break;

        case 'D':
            touchEnabled = !touchEnabled;
            break;

        case 'M':
            enterWebMode();
            return;

        case 'L':
            sdLogger.toggleEnabled();
            break;

        case 'A':
            resetCounters();
            break;

        case 'S':
            frequencyManager.toggleScan();
            applyFrequencyChange(frequencyManager.currentFrequencyHz());
            return;

        case 'Z':
            applyFrequencyChange(frequencyManager.selectPreviousPreset());
            return;

        case 'X':
            applyFrequencyChange(frequencyManager.selectNextPreset());
            return;

        // Simple page left/right on nearby top-row keys.
        case 'I':
        case '.':
        case '>':
        case ']':
            closeHelp();
            if (activePage == DisplayPage::Home) {
                moveHomeSelection(1);
            } else {
                goToPage(nextDisplayPage(activePage));
            }
            break;

        case 'U':
        case ',':
        case '<':
        case '[':
            closeHelp();
            if (activePage == DisplayPage::Home) {
                moveHomeSelection(-1);
            } else {
                goToPage(previousDisplayPage(activePage));
            }
            break;

        default:
            break;
    }

    forceDisplayRefresh();
}

void handleTrackballEvent(TrackballEvent event) {
    if (event == TrackballEvent::None) {
        return;
    }

    markUserActivity();

    if (event == TrackballEvent::Press) {
        if (activePage == DisplayPage::Home) {
            selectHomeTile(homeSelection);
        } else {
            closeHelp();
            openHome();
        }

        forceDisplayRefresh();
    }
}

void handleTouchEvent(const TouchEvent& event) {
    if (event.type == TouchEventType::None || !touchEnabled) {
        return;
    }

    if (millis() < suppressTouchUntilMs) {
        return;
    }

    markUserActivity();

    if (event.type != TouchEventType::Tap) {
        return;
    }

    const uint32_t now = millis();
    if (now - lastTouchActionMs < TOUCH_ACTION_DEBOUNCE_MS) {
        return;
    }
    lastTouchActionMs = now;

    if (touchInWebButton(event)) {
        closeHelp();
        enterWebMode();
        return;
    }

    if (touchInHomeButton(event)) {
        closeHelp();
        openHome();
        forceDisplayRefresh();
        return;
    }

    if (touchInHelpButton(event)) {
        handleHelpButtonTouch();
        forceDisplayRefresh();
        return;
    }

    if (activePage == DisplayPage::Home) {
        const int8_t tile = homeTileFromTouch(event.x, event.y);

        if (tile >= 0) {
            selectHomeTile(static_cast<uint8_t>(tile));
            forceDisplayRefresh();
        }
    }
}

void processInput() {
    if (wifiEditActive()) {
        const char key = keyboard.readKey();

        if (key == 0) {
            lastKeyboardKey = 0;
        } else if (key != lastKeyboardKey) {
            lastKeyboardKey = key;
            handleWifiEditKey(key);
        }

        if (trackball.poll() == TrackballEvent::Press) {
            saveWifiEdit();
            return;
        }

        // Touch is intentionally ignored while editing Wi-Fi fields.
        touchInput.poll();

        while (Serial.available() > 0) {
            handleWifiEditKey(static_cast<char>(Serial.read()));
        }

        return;
    }

    const char key = keyboard.readKey();

    if (key == 0) {
        lastKeyboardKey = 0;
    } else if (key != lastKeyboardKey) {
        lastKeyboardKey = key;
        handleKey(key);
    }

    handleTrackballEvent(trackball.poll());

    handleTouchEvent(touchInput.poll());

    while (Serial.available() > 0) {
        handleKey(static_cast<char>(Serial.read()));
    }
}

AppStatus buildStatus() {
    AppStatus status;

    status.activePage = activePage;
    status.counters.validFrames = validFrames;
    status.counters.gpsFrames = gpsFrames;
    status.counters.rejectedFrames = rejectedFrames;
    status.counters.radioAbortedFrames = receiver.abortedFrames();
    status.counters.peakRssiDbm = peakRssiDbm;

    status.logger = sdLogger.status();
    status.battery = BatteryMonitor::read();

    if (hasLastTelemetry) {
        status.msSinceLastValidFrame = millis() - lastValidFrameMs;
        status.signalLost =
            status.msSinceLastValidFrame >= SIGNAL_LOST_MS;
    }

    status.localGpsChars = localGps.charsProcessed();
    status.localGpsPassed = localGps.passedChecksumCount();
    status.localGpsFailed = localGps.failedChecksumCount();
    status.localGpsFix = lastNavigation.localFixValid;
    status.localGpsSats = lastNavigation.localSatellites;

    status.screenBrightnessPercent = powerSettings.screenBrightnessPercent();
    status.effectiveScreenBrightnessPercent =
        powerSettings.effectiveScreenBrightnessPercent();
    status.keyboardBrightness = powerSettings.keyboardBrightness();
    status.tftEnabled = true;
    status.touchAvailable = touchInput.available();
    status.touchEnabled = touchEnabled;
    status.webModeEnabled = webModeEnabled;
    status.webServerRunning = webDashboard.running();

    status.wifiEditActive = wifiEditActive();
    status.wifiEditPassword = wifiEditField == WifiEditField::Password;
    status.wifiEditNumericMode = wifiEditMode == 1;

    const char* wifiModeText =
        wifiEditMode == 1 ? "123" :
        wifiEditMode == 2 ? "SYM" :
                            "ABC";
    strncpy(status.wifiEditMode, wifiModeText, sizeof(status.wifiEditMode) - 1);
    status.wifiEditMode[sizeof(status.wifiEditMode) - 1] = '\0';

    if (wifiEditField == WifiEditField::Ssid) {
        strncpy(status.wifiEditField, "SSID", sizeof(status.wifiEditField) - 1);
    } else if (wifiEditField == WifiEditField::Password) {
        strncpy(status.wifiEditField, "Password", sizeof(status.wifiEditField) - 1);
    } else {
        status.wifiEditField[0] = '\0';
    }

    status.wifiEditField[sizeof(status.wifiEditField) - 1] = '\0';
    strncpy(status.wifiEditValue, wifiEditBuffer, sizeof(status.wifiEditValue) - 1);
    status.wifiEditValue[sizeof(status.wifiEditValue) - 1] = '\0';
    status.displayDimmed = powerSettings.displayDimmed();
    status.dimmingEnabled = powerSettings.dimmingEnabled();
    status.dimTimeoutSeconds = powerSettings.dimTimeoutSeconds();

    const uint32_t now = millis();
    const uint32_t elapsed =
        now >= lastUserActivityMs ? now - lastUserActivityMs : 0;

    if (status.dimmingEnabled &&
        !status.displayDimmed &&
        elapsed < powerSettings.dimTimeoutMs()) {
        status.secondsUntilDim =
            (powerSettings.dimTimeoutMs() - elapsed + 999) / 1000;
    } else {
        status.secondsUntilDim = 0;
    }

    status.network = sondeWifi.status();
    status.prediction = onlinePrediction.info();
    status.frequency = frequencyManager.status(millis());

    return status;
}

void handlePowerDimming() {
    if (helpOpen()) {
        if (powerSettings.setDisplayDimmed(false)) {
            applyPowerOutputs();
            forceDisplayRefresh();
        }

        return;
    }

    const uint32_t now = millis();
    const uint32_t inactiveMs =
        now >= lastUserActivityMs ? now - lastUserActivityMs : 0;

    const bool shouldDim =
        powerSettings.dimmingEnabled() &&
        inactiveMs >= powerSettings.dimTimeoutMs();

    if (powerSettings.setDisplayDimmed(shouldDim)) {
        applyPowerOutputs();
        forceDisplayRefresh();
    }
}

void refreshDisplay(bool force = false) {
    const uint32_t now = millis();

    if (!force &&
        now - lastDisplayRefreshMs < IDLE_DISPLAY_REFRESH_MS) {
        return;
    }

    lastDisplayRefreshMs = now;

    if (hasLastTelemetry) {
        lastNavigation =
            calculateNavigation(localGps, lastTelemetry, lastGpsUsable);
    } else {
        SondeTelemetry blank;
        lastNavigation =
            calculateNavigation(localGps, blank, false);
    }

    const AppStatus status = buildStatus();

    display.showPage(
        activePage,
        hasLastTelemetry ? &lastTelemetry : nullptr,
        lastGpsUsable,
        lastNavigation,
        status,
        homeSelection
    );
}

void printGps3Raw(const SondeTelemetry& value) {
    Serial.print("GPS3 raw:       ");

    for (uint8_t i = 0; i < value.gps3RawLength; ++i) {
        Serial.printf("%02X", value.gps3Raw[i]);

        if (i + 1 < value.gps3RawLength) {
            Serial.print(' ');
        }
    }

    Serial.println();
}

void printNavigation(const NavigationInfo& navigation) {
    if (!navigation.localFixValid) {
        Serial.printf(
            "Local GPS:      waiting  sats=%u  age=%lu ms\n",
            navigation.localSatellites,
            static_cast<unsigned long>(navigation.localFixAgeMs)
        );
        return;
    }

    Serial.printf(
        "Local GPS:      %.6f, %.6f  alt=%.1f m  sats=%u  hdop=%.1f\n",
        navigation.localLatitude,
        navigation.localLongitude,
        navigation.localAltitudeMetres,
        navigation.localSatellites,
        navigation.localHdop
    );

    if (navigation.navValid) {
        Serial.printf(
            "Navigation:     range=%.1f m  bearing=%.1f deg  elev=%+.1f deg  line=%.1f m\n",
            navigation.distanceMetres,
            navigation.bearingDegrees,
            navigation.elevationDegrees,
            navigation.straightLineMetres
        );
    } else {
        Serial.println("Navigation:     waiting for local and sonde GPS fixes");
    }
}

void printTelemetry(
    const SondeTelemetry& value,
    bool gpsPositionUsable,
    const NavigationInfo& navigation,
    const LoggerStatus& loggerStatus
) {
    if (!SERIAL_VERBOSE_FRAMES) {
        if (SERIAL_FRAME_SUMMARY) {
            Serial.printf(
                "RS41 %s frame=%u rssi=%d peak=%d gps=%s",
                value.serial,
                value.frameNumber,
                value.rssiDbm,
                peakRssiDbm,
                gpsPositionUsable ? "yes" : "no"
            );

            if (gpsPositionUsable) {
                Serial.printf(
                    " lat=%.6f lon=%.6f alt=%.1fm sats=%u",
                    value.latitude,
                    value.longitude,
                    value.altitudeMetres,
                    value.satellites
                );
            }

            if (navigation.navValid) {
                Serial.printf(
                    " range=%.0fm brg=%.0f",
                    navigation.distanceMetres,
                    navigation.bearingDegrees
                );
            }

            Serial.printf(
                " log=%s freq=%.3fMHz ok=%lu gps=%lu bad=%lu\n",
                loggerStatus.enabled
                    ? (loggerStatus.lastWriteOk ? "ok" : "on")
                    : "off",
                receiver.frequencyHz() / 1000000.0,
                static_cast<unsigned long>(validFrames),
                static_cast<unsigned long>(gpsFrames),
                static_cast<unsigned long>(rejectedFrames)
            );
        }

        return;
    }

    Serial.println();

    if (gpsPositionUsable) {
        Serial.println("========== RS41 FRAME VALID ==========");
    } else {
        Serial.println("====== RS41 VALID - GPS NOT FIXED ====");
    }

    Serial.printf("Serial:         %s\n", value.serial);
    Serial.printf("Frame:          %u\n", value.frameNumber);
    Serial.printf("RSSI:           %d dBm\n", value.rssiDbm);
    Serial.printf("Peak RSSI:      %d dBm\n", peakRssiDbm);
    Serial.printf(
        "FEC corrected:  %u byte(s)\n",
        value.correctedErrors
    );

    Serial.printf(
        "GPS1:           seen=%s crc=%s\n",
        value.gps1BlockSeen ? "yes" : "no",
        value.gps1CrcValid ? "OK" : "NO"
    );

    Serial.printf(
        "GPS3:           seen=%s crc=%s sats=%u sAcc=%.1f pDOP=%.1f\n",
        value.gps3BlockSeen ? "yes" : "no",
        value.gps3CrcValid ? "OK" : "NO",
        value.satellites,
        value.speedAccuracyMps,
        value.positionDop
    );

    if (value.gpsInfoValid) {
        Serial.printf("GPS week:       %u\n", value.gpsWeek);
        Serial.printf(
            "GPS TOW:        %lu ms\n",
            static_cast<unsigned long>(value.gpsTowMs)
        );
    } else {
        Serial.printf(
            "GPS time:       not valid yet  week=%u tow=%lu\n",
            value.gpsWeek,
            static_cast<unsigned long>(value.gpsTowMs)
        );
    }

    if (gpsPositionUsable) {
        Serial.printf("Latitude:       %.6f\n", value.latitude);
        Serial.printf("Longitude:      %.6f\n", value.longitude);
        Serial.printf("Altitude:       %.2f m\n", value.altitudeMetres);
        Serial.printf("Horizontal:     %.2f m/s\n", value.horizontalSpeedMps);
        Serial.printf("Vertical:       %+.2f m/s\n", value.verticalSpeedMps);
        Serial.printf("Heading:        %.1f deg\n", value.headingDegrees);
    } else {
        Serial.println("Position:       ignored until GPS3 CRC OK and sats >= 4");
        printGps3Raw(value);
    }

    printNavigation(navigation);

    Serial.printf(
        "SD logging:     available=%u enabled=%u frames=%lu last=%s file=%s\n",
        loggerStatus.available ? 1 : 0,
        loggerStatus.enabled ? 1 : 0,
        static_cast<unsigned long>(loggerStatus.framesLogged),
        loggerStatus.lastWriteOk ? "OK" : "not written",
        loggerStatus.activePath[0] ? loggerStatus.activePath : "--"
    );

    if (loggerStatus.lastError[0] != '\0') {
        Serial.printf("SD error:       %s\n", loggerStatus.lastError);
    }

    Serial.printf(
        "Frequency:      %.3f MHz\n",
        receiver.frequencyHz() / 1000000.0
    );

    Serial.printf(
        "Counters:       valid=%lu gps=%lu rejected=%lu radio-aborted=%lu\n",
        static_cast<unsigned long>(validFrames),
        static_cast<unsigned long>(gpsFrames),
        static_cast<unsigned long>(rejectedFrames),
        static_cast<unsigned long>(receiver.abortedFrames())
    );
    Serial.println("======================================");
    Serial.println();
}

void printDecoderFailure(const Rs41DecodeResult& result) {
    if (!SERIAL_DECODE_REJECTS) {
        return;
    }

    Serial.printf(
        "DECODE REJECTED: %s  RSSI=%d dBm  valid=%lu gps=%lu rejected=%lu\n",
        Rs41Decoder::statusText(result.status),
        result.telemetry.rssiDbm,
        static_cast<unsigned long>(validFrames),
        static_cast<unsigned long>(gpsFrames),
        static_cast<unsigned long>(rejectedFrames)
    );
}
}

void setup() {
    Serial.begin(115200);

    const uint32_t waitStarted = millis();
    while (!Serial && millis() - waitStarted < 5000) {
        delay(10);
    }

    display.begin();
    keyboard.begin();
    trackball.begin();
    powerSettings.begin();
    applyPowerOutputs();
    touchInput.begin();
    BatteryMonitor::begin();
    localGps.begin(38400);
    frequencyManager.begin();
    lastUserActivityMs = millis();

    Serial.println();
    Serial.println("========================================");
    Serial.printf(" %s %s - Country presets/Web controls build\n", VersionInfo::APP_NAME, VersionInfo::VERSION);
    Serial.println("========================================");
    Serial.println("Press SPACE on the T-Deck keyboard to start.");
    Serial.println("After startup, Home appears. SPACE cycles Help -> Icons -> About -> close.");
    Serial.println("Pages: Q/W/E/R/T/Y/F/O or touch Home tiles. Y opens Settings. H returns Home.");
    Serial.println("Touch: Home tiles, Web/Home/Info bar. N/C Wi-Fi, G country, V source.");
    Serial.println();

    waitForSplashContinue();
    waitForKeyboardRelease();

    activePage = DisplayPage::Home;
    pageBeforeHelp = DisplayPage::Home;
    hasLastTelemetry = false;
    lastGpsUsable = false;
    applyPowerOutputs();

    // Fully blank the display after the splash and do not draw any boot pages
    // on top of it. This avoids retained ST7789 RAM / stale page overlays after
    // soft reset or re-upload.
    display.resetScreen();

    const bool sdOk = sdLogger.begin();

    Serial.printf(
        "SD logger: %s\n",
        sdOk ? "ready" : "not available"
    );

    sondeWifi.begin();
    onlinePrediction.begin();

    const NetworkStatus networkStatus = sondeWifi.status();
    const PredictionInfo predictionInfo = onlinePrediction.info();

    Serial.printf(
        "Wi-Fi: %s\n",
        networkStatus.status
    );

    Serial.printf(
        "Online prediction: %s\n",
        predictionInfo.status
    );

    Serial.println("Starting SX1262 receiver...");

    if (!receiver.begin()) {
        Serial.println("FATAL: radio initialisation failed.");

        while (true) {
            localGps.update();
            delay(1000);
        }
    }

    tuneReceiverTo(frequencyManager.currentFrequencyHz());

    Serial.println();
    Serial.println("RADIO READY");
    Serial.println("Waiting for RS41 frames...");

    activePage = DisplayPage::Home;
    pageBeforeHelp = DisplayPage::Home;
    display.resetScreen();
    refreshDisplay(true);
}

void loop() {
    sondeWifi.update();
    frequencyManager.update();
    localGps.update();

    if (webModeEnabled) {
        processWebModeInput();
    } else {
        processInput();
    }

    localGps.update();

    receiver.update();
    updateFrequencyScan();
    localGps.update();

    if (webModeEnabled) {
        updateWebMode();
    }

    if (!receiver.frameAvailable()) {
        if (!webModeEnabled) {
            handlePowerDimming();
            refreshDisplay(false);
        }
        delay(1);
        return;
    }

    const Rs41DecodeResult result = decoder.decode(
        receiver.frameData(),
        receiver.frameLength(),
        receiver.frameRssi()
    );

    if (result.status == Rs41DecodeStatus::Valid ||
        result.status == Rs41DecodeStatus::ValidNoGpsFix) {
        ++validFrames;

        if (result.status == Rs41DecodeStatus::Valid) {
            ++gpsFrames;
        }

        const bool gpsUsable =
            result.status == Rs41DecodeStatus::Valid;

        lastTelemetry = result.telemetry;
        lastGpsUsable = gpsUsable;
        hasLastTelemetry = true;
        lastValidFrameMs = millis();

        if (lastTelemetry.rssiDbm > peakRssiDbm) {
            peakRssiDbm = lastTelemetry.rssiDbm;
        }

        frequencyManager.noteValidFrame(
            lastTelemetry.serial,
            lastTelemetry.rssiDbm,
            millis()
        );

        lastNavigation =
            calculateNavigation(localGps, lastTelemetry, lastGpsUsable);

        const BatteryState battery = BatteryMonitor::read();

        sdLogger.logFrame(
            lastTelemetry,
            lastGpsUsable,
            lastNavigation,
            battery,
            millis()
        );

        onlinePrediction.update(
            lastTelemetry,
            lastGpsUsable,
            sondeWifi.connected(),
            lastNavigation
        );

        const LoggerStatus loggerStatus = sdLogger.status();

        printTelemetry(
            lastTelemetry,
            lastGpsUsable,
            lastNavigation,
            loggerStatus
        );

        const PredictionInfo predictionInfo = onlinePrediction.info();

        if (SERIAL_PREDICTION_UPDATES && predictionInfo.configured) {
            Serial.printf(
                "SondeHub prediction: %s",
                predictionInfo.status
            );

            if (predictionInfo.available) {
                Serial.printf(
                    "  target=%.6f,%.6f source=%s time=%s",
                    predictionInfo.latitude,
                    predictionInfo.longitude,
                    predictionInfo.source,
                    predictionInfo.predictionTime
                );

                if (predictionInfo.targetNavValid) {
                    Serial.printf(
                        " range=%.1f m bearing=%.1f",
                        predictionInfo.targetRangeMetres,
                        predictionInfo.targetBearingDegrees
                    );
                }
            }

            Serial.println();
        }

        if (webModeEnabled) {
            refreshWebDashboardSnapshot(true);
            webDashboard.handleClient();
        } else {
            refreshDisplay(true);
        }
    } else {
        ++rejectedFrames;
        frequencyManager.noteFrameRssi(result.telemetry.rssiDbm);
        printDecoderFailure(result);

        if (!webModeEnabled) {
            const AppStatus status = buildStatus();

            display.showDecodeFailure(
                Rs41Decoder::statusText(result.status),
                result.telemetry.rssiDbm,
                status
            );
        } else {
            refreshWebDashboardSnapshot(false);
            webDashboard.handleClient();
        }
    }

    receiver.releaseFrame();
}
