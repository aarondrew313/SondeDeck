#include "pages.h"

#include "../draw.h"

using namespace Draw;

void drawLocalGpsPage(const PageContext& context) {
    const NavigationInfo& nav = context.navigation;
    const LocalGpsStatus& gps = context.status.localGps;
    char buffer[80];

    snprintf(buffer, sizeof(buffer), "Fix: %s", nav.localFixValid ? "VALID" : "WAITING");
    line(38, buffer, nav.localFixValid ? Colour::GREEN : Colour::AMBER, 2);

    snprintf(buffer, sizeof(buffer), "Sats: %u   hDOP %.1f", nav.localSatellites, nav.localHdop);
    line(72, buffer);

    snprintf(buffer, sizeof(buffer), "Age:  %lu ms", static_cast<unsigned long>(nav.localFixAgeMs));
    line(92, buffer);

    snprintf(buffer, sizeof(buffer), "Lat:  %.6f", nav.localLatitude);
    line(118, buffer);

    snprintf(buffer, sizeof(buffer), "Lon:  %.6f", nav.localLongitude);
    line(138, buffer);

    snprintf(buffer, sizeof(buffer), "Alt:  %.1f m", nav.localAltitudeMetres);
    line(158, buffer);

    snprintf(buffer, sizeof(buffer), "NMEA chars %lu  OK %lu  BAD %lu",
             static_cast<unsigned long>(gps.charsProcessed), static_cast<unsigned long>(gps.checksumPassed),
             static_cast<unsigned long>(gps.checksumFailed));
    line(184, buffer, Colour::GREY);
}
