#include "pages.h"

#include "../../config/version.h"
#include "../draw.h"

using namespace Draw;

namespace {
void drawLines(int16_t firstY, int16_t spacing, const char* const* lines, uint8_t count) {
    for (uint8_t i = 0; i < count; ++i) {
        line(static_cast<int16_t>(firstY + i * spacing), lines[i]);
    }
}
}

void drawHelpPage() {
    static const char* const PAGE_KEYS[] = {
        "Q Overview    W Sonde",
        "E Recovery    R Local GPS",
        "T Logging     Y Settings",
        "F Frequency   O Online",
    };
    static const char* const ACTION_KEYS[] = {
        "U/I Page      Z/X Frequency",
        "S Scan on/off L Log  V source",
        "B Screen      K Keyboard",
        "P Auto dim    A Reset",
        "N/C Wi-Fi    G country",
    };

    drawLines(42, 18, PAGE_KEYS, 4);
    drawLines(120, 18, ACTION_KEYS, 5);
}

void drawHelpIconsPage() {
    line(38, "Top bar icons", Colour::GREEN, 2);

    line(66, "G12/G06 local GPS sats");
    line(84, "G.. GPS data/no fix  G-- none");

    static const char* const ICONS[] = {
        "S+ sonde GPS  S? no GPS",
        "S-- no sonde",
        "R+ recoverable  R? missing one",
        "LOG logging  SD idle  SD! error",
        "LCK valid freq  SCN scan  F-- none",
        "ONL online  W.. waiting  W-- off",
    };
    drawLines(104, 18, ICONS, 6);
}

void drawAboutPage() {
    char buffer[96];

    snprintf(buffer, sizeof(buffer), "%s %s", VersionInfo::APP_NAME, VersionInfo::VERSION);
    line(38, buffer, Colour::GREEN, 2);

    snprintf(buffer, sizeof(buffer), "%s firmware by %s", VersionInfo::APP_NAME, VersionInfo::AUTHOR);
    line(66, buffer);

    snprintf(buffer, sizeof(buffer), "Hardware: %s", VersionInfo::HARDWARE);
    line(90, buffer);

    snprintf(buffer, sizeof(buffer), "Radio: %s   Sonde: %s", VersionInfo::RADIO, VersionInfo::SONDE_SUPPORT);
    line(108, buffer);

    clearField(10, 132, Screen::WIDTH - 20, 76);
}
