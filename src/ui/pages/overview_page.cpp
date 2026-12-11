#include "pages.h"

#include "../draw.h"
#include "../format.h"

using namespace Draw;

namespace {
void drawWaitingForSonde(const PageContext& context) {
    const FrequencyStatus& freq = context.status.frequency;
    const NavigationInfo& nav = context.navigation;
    char buffer[80];
    char frequency[24];

    line(48, "Waiting for RS41 frames", Colour::WHITE, 2);

    formatFrequency(frequency, sizeof(frequency), freq.currentFrequencyHz);
    snprintf(buffer, sizeof(buffer), "%s  %s  %s", frequency, freq.sourceMode, freq.mode);
    line(80, buffer, freq.scanEnabled ? Colour::AMBER : Colour::GREY);

    snprintf(buffer, sizeof(buffer), "%s  %s %s", freq.country, freq.siteName, freq.siteCode);
    fieldText(10, 100, 300, 13, buffer, Colour::GREEN, 1);

    if (freq.presetMode) {
        snprintf(buffer, sizeof(buffer), "Preset %u/%u  G country on Settings",
                 static_cast<unsigned>(freq.presetIndex + 1), static_cast<unsigned>(freq.presetCount));
    } else {
        snprintf(buffer, sizeof(buffer), "Set freq  Z/X %.1f MHz step", freq.scanStepHz / 1000000.0);
    }
    line(120, buffer, Colour::GREY);

    snprintf(buffer, sizeof(buffer), "Local GPS: %s  sats %u", nav.localFixValid ? "OK" : "WAIT",
             nav.localSatellites);
    line(146, buffer, nav.localFixValid ? Colour::GREEN : Colour::AMBER);

    if (freq.scanEnabled) {
        line(174, "Scanning: S stops, Z/X steps", Colour::AMBER);
    } else {
        line(174, "F Frequency, S scan, V source", Colour::GREY);
    }
}

void drawSondePosition(const SondeTelemetry& t) {
    char buffer[32];

    formatNumber(buffer, sizeof(buffer), t.latitude, 6);
    labelValue(10, 96, "LAT", buffer);
    formatNumber(buffer, sizeof(buffer), t.longitude, 6);
    labelValue(10, 116, "LON", buffer);
    formatNumber(buffer, sizeof(buffer), t.altitudeMetres, 1, "m");
    labelValue(10, 136, "ALT", buffer);

    formatSignedNumber(buffer, sizeof(buffer), t.verticalSpeedMps, 1, "m/s");
    labelValue(174, 96, "V/S", buffer);
    formatNumber(buffer, sizeof(buffer), t.horizontalSpeedMps, 1, "m/s");
    labelValue(174, 116, "H/S", buffer);
    formatNumber(buffer, sizeof(buffer), t.headingDegrees, 0, "deg");
    labelValue(174, 136, "HDG", buffer);
}
}

void drawOverviewPage(const PageContext& context) {
    if (!context.sonde.heard) {
        drawWaitingForSonde(context);
        return;
    }

    const SondeTelemetry& t = context.sonde.telemetry;
    const NavigationInfo& nav = context.navigation;
    const AppStatus& status = context.status;
    char buffer[80];

    line(38, t.serial, Colour::GREEN, 2, 10, 160);
    snprintf(buffer, sizeof(buffer), "%d dBm", t.rssiDbm);
    rightFieldText(Screen::WIDTH - 10, 38, 120, 22, buffer, Colour::WHITE, 2);

    snprintf(buffer, sizeof(buffer), "Frame %u", t.frameNumber);
    line(66, buffer, Colour::WHITE, 1, 10, 120);
    snprintf(buffer, sizeof(buffer), "%u sat  pDOP %.1f", t.satellites, t.positionDop);
    rightFieldText(Screen::WIDTH - 10, 66, 130, 13, buffer, Colour::WHITE, 1);

    tft().drawFastHLine(0, 82, Screen::WIDTH, Colour::GREY);

    if (context.sonde.gpsUsable) {
        drawSondePosition(t);
    } else {
        line(98, "Valid RS41 frame");
        line(118, "Waiting for sonde GPS fix", Colour::AMBER);
    }

    if (status.signalLost) {
        snprintf(buffer, sizeof(buffer), "TARGET: LAST SEEN  %.0fs ago", status.msSinceLastFrame / 1000.0);
        line(162, buffer, Colour::AMBER);
    } else {
        snprintf(buffer, sizeof(buffer), "TARGET: LIVE  GPS1 %s GPS3 %s FEC %u", t.gps1CrcValid ? "OK" : "NO",
                 t.gps3CrcValid ? "OK" : "NO", t.correctedErrors);
        line(162, buffer, Colour::GREEN);
    }

    if (nav.navValid) {
        char range[16];
        formatDistance(range, sizeof(range), nav.distanceMetres);
        snprintf(buffer, sizeof(buffer), "RNG %s  BRG %.0f true  ELE %+.0f", range, nav.bearingDegrees,
                 nav.elevationDegrees);
        line(184, buffer, Colour::GREEN);
    } else if (!nav.localFixValid) {
        snprintf(buffer, sizeof(buffer), "LOCAL GPS WAIT  sats %u", nav.localSatellites);
        line(184, buffer, Colour::AMBER);
    } else {
        line(184, "NAV WAIT: sonde GPS", Colour::AMBER);
    }

    char frequency[24];
    formatFrequency(frequency, sizeof(frequency), status.frequency.currentFrequencyHz);
    snprintf(buffer, sizeof(buffer), "%s %s %s %s", frequency, status.frequency.country,
             status.frequency.siteName, status.frequency.siteCode);
    fieldText(10, 198, 300, 13, buffer, Colour::GREY, 1);
}
