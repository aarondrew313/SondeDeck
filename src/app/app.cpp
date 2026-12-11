#include "app.h"

#include "../power/battery_monitor.h"
#include "app_state.h"
#include "backlight_control.h"
#include "devices.h"
#include "frame_handler.h"
#include "input_router.h"
#include "screen_refresh.h"
#include "serial_report.h"
#include "tuning.h"
#include "web_mode.h"

namespace app {
namespace {
constexpr uint32_t GPS_BAUD = 38400;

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

// The keyboard can keep reporting the Space that dismissed the splash for a
// moment; wait until it has been quiet so it does not also open Help.
void waitForKeyboardRelease() {
    uint32_t quietSince = millis();

    while (millis() - quietSince < 300) {
        localGps.update();
        if (keyboard.readKey() != 0) {
            quietSince = millis();
        }
        while (Serial.available() > 0) {
            Serial.read();
            quietSince = millis();
        }
        delay(20);
    }
}

void startServices() {
    Serial.printf("SD logger: %s\n", sdLogger.begin() ? "ready" : "not available");

    wifi.begin();
    prediction.begin();
    Serial.printf("Wi-Fi: %s\n", wifi.status().status);
    Serial.printf("Online prediction: %s\n", prediction.info().status);
}

void startRadio() {
    Serial.println("Starting SX1262 receiver...");

    if (!receiver.begin()) {
        Serial.println("FATAL: radio initialisation failed.");
        while (true) {
            localGps.update();
            delay(1000);
        }
    }

    tuneTo(frequencyManager.currentFrequencyHz());
    Serial.println();
    Serial.println("RADIO READY");
    Serial.println("Waiting for RS41 frames...");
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
    applyBacklight();
    touch.begin();
    BatteryMonitor::begin();
    localGps.begin(GPS_BAUD);
    frequencyManager.begin();
    state.lastUserActivityMs = millis();

    printStartupBanner();
    waitForSplashContinue();
    waitForKeyboardRelease();

    // Blank the panel fully after the splash so nothing stale survives a
    // soft reset.
    display.resetScreen();

    startServices();
    startRadio();

    display.resetScreen();
    refreshDisplay(true);
}

void loop() {
    wifi.update();
    frequencyManager.update();
    localGps.update();

    if (state.webMode) {
        processWebModeInput();
    } else {
        processInput();
    }

    // GPS is polled between steps so its UART buffer never overflows.
    localGps.update();
    receiver.update();
    updateScan();
    localGps.update();

    if (state.webMode) {
        updateWebMode();
    }

    if (receiver.frameAvailable()) {
        handleCapturedFrame();
        return;
    }

    if (!state.webMode) {
        updateAutoDim();
        refreshDisplay(false);
    }
    delay(1);
}

}
