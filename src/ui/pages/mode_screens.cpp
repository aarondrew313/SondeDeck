#include "pages.h"

#include "../../config/version.h"
#include "../draw.h"

using namespace Draw;

void drawSplashBackground() {
    logo();
    // Name centred on the screen, version tucked in to its right.
    centreTextAt(108, VersionInfo::APP_NAME, Colour::GREEN, 2);
    textAt(218, 116, VersionInfo::VERSION, Colour::GREY, 1);
    centreTextAt(140, "Created by A-NET");
    centreTextAt(160, "RS41 recovery receiver", Colour::GREY);
    tft().drawFastHLine(58, 184, Screen::WIDTH - 116, Colour::GREEN);
}

void drawSplashPrompt(bool visible) {
    clearField(0, 196, Screen::WIDTH, 16);
    if (visible) {
        centreTextAt(198, "Press SPACE to continue");
    }
}

void drawWebModeBackground() {
    logo();
    centreTextAt(102, VersionInfo::APP_NAME, Colour::GREEN, 2);
    textAt(218, 110, VersionInfo::VERSION, Colour::GREY, 1);

    tft().drawFastHLine(72, 132, Screen::WIDTH - 144, Colour::GREEN);
    centreTextAt(140, "WEB MODE", Colour::GREEN);
    tft().drawFastHLine(72, 156, Screen::WIDTH - 144, Colour::GREEN);
}

void drawWebModeStatus(bool serverRunning, const char* ipAddress, const char* webStatus) {
    constexpr int16_t X = 34;
    constexpr int16_t W = Screen::WIDTH - 68;
    char buffer[96];

    centreFieldText(X, 166, W, 14, serverRunning ? "Web dashboard active" : "Waiting for hotspot/Wi-Fi",
                    serverRunning ? Colour::WHITE : Colour::AMBER);

    if (serverRunning && ipAddress != nullptr && ipAddress[0] != '\0') {
        snprintf(buffer, sizeof(buffer), "http://%s/", ipAddress);
    } else {
        snprintf(buffer, sizeof(buffer), "%s",
                 webStatus != nullptr && webStatus[0] != '\0' ? webStatus : "waiting for Wi-Fi");
    }
    centreFieldText(X, 184, W, 14, buffer, Colour::GREEN);

    centreFieldText(X, 204, W, 14, "Capture/decode still running", Colour::GREY);
    centreTextAt(224, "SPACE to exit");
}

void drawRejectBody(const char* reason, int8_t rssiDbm) {
    char buffer[64];

    line(58, "Decode rejected", Colour::AMBER, 2);
    line(92, reason);

    snprintf(buffer, sizeof(buffer), "RSSI %d dBm", rssiDbm);
    line(116, buffer, Colour::GREY);
}
