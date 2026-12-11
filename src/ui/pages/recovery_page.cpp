#include "pages.h"

#include "../draw.h"
#include "../format.h"

using namespace Draw;

namespace {
// Shown instead of the range display until a recovery target exists.
void drawWaiting(const char* headline, const char* detail, uint16_t detailColour = Colour::GREY) {
    line(42, headline, Colour::AMBER, 2);
    if (detail != nullptr) {
        line(76, detail, detailColour);
    } else {
        blankLine(76);
    }
    blankLine(96, 2);
    blankLine(126, 2);
    blankLine(160);
    blankLine(180);
}
}

void drawRecoveryPage(const PageContext& context) {
    const NavigationInfo& nav = context.navigation;
    char buffer[80];
    char range[16];

    if (!nav.localFixValid) {
        line(42, "Local GPS waiting", Colour::AMBER, 2);
        snprintf(buffer, sizeof(buffer), "Sats %u  hDOP %.1f", nav.localSatellites, nav.localHdop);
        line(76, buffer);
        line(104, "Go outside or wait for GNSS lock.", Colour::GREY);
        blankLine(126, 2);
        blankLine(160);
        blankLine(180);
        return;
    }

    if (!context.sonde.heard || !nav.sondeFixValid) {
        drawWaiting("Waiting for sonde GPS", "No recovery target yet.");
        return;
    }

    if (!nav.navValid) {
        drawWaiting("Recovery not valid yet", nullptr);
        return;
    }

    if (context.status.signalLost) {
        snprintf(buffer, sizeof(buffer), "Target: LAST SEEN  %.0fs ago", context.status.msSinceLastFrame / 1000.0);
        line(36, buffer, Colour::AMBER);
    } else {
        line(36, "Target: LIVE", Colour::GREEN);
    }

    formatDistance(range, sizeof(range), nav.distanceMetres);
    snprintf(buffer, sizeof(buffer), "RNG %s", range);
    line(58, buffer, Colour::GREEN, 3);

    snprintf(buffer, sizeof(buffer), "BRG %.0f true", nav.bearingDegrees);
    line(96, buffer, Colour::WHITE, 2);

    snprintf(buffer, sizeof(buffer), "ELE %+.1f deg", nav.elevationDegrees);
    line(126, buffer, Colour::WHITE, 2);

    formatDistance(range, sizeof(range), nav.straightLineMetres);
    snprintf(buffer, sizeof(buffer), "Line %s   Rel alt %+.1f m", range, nav.relativeAltitudeMetres);
    line(160, buffer);

    snprintf(buffer, sizeof(buffer), "Local GPS OK  sats %u  hDOP %.1f", nav.localSatellites, nav.localHdop);
    line(180, buffer, Colour::GREY);
}
