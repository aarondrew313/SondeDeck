#include "pages.h"

#include "../draw.h"

using namespace Draw;

void drawSondePage(const PageContext& context) {
    if (!context.sonde.heard) {
        line(56, "No sonde frame yet", Colour::AMBER, 2);
        for (int16_t y = 92; y <= 182; y += 18) {
            blankLine(y);
        }
        return;
    }

    const SondeTelemetry& t = context.sonde.telemetry;
    char buffer[80];

    snprintf(buffer, sizeof(buffer), "Serial: %s", t.serial);
    line(38, buffer, Colour::GREEN);

    snprintf(buffer, sizeof(buffer), "Frame:  %u", t.frameNumber);
    line(56, buffer);

    snprintf(buffer, sizeof(buffer), "RSSI:   %d dBm   peak %d", t.rssiDbm, context.status.counters.peakRssiDbm);
    line(74, buffer);

    snprintf(buffer, sizeof(buffer), "FEC:    %u byte(s)", t.correctedErrors);
    line(92, buffer);

    snprintf(buffer, sizeof(buffer), "GPS1:   %s   GPS3: %s", t.gps1CrcValid ? "OK" : "NO",
             t.gps3CrcValid ? "OK" : "NO");
    line(110, buffer);

    snprintf(buffer, sizeof(buffer), "Sats:   %u   pDOP %.1f   sAcc %.1f", t.satellites, t.positionDop,
             t.speedAccuracyMps);
    line(128, buffer);

    snprintf(buffer, sizeof(buffer), "GPS:    week %u tow %lu", t.gpsWeek, static_cast<unsigned long>(t.gpsTowMs));
    line(146, buffer);

    if (context.sonde.gpsUsable) {
        snprintf(buffer, sizeof(buffer), "LLA: %.5f %.5f %.1fm", t.latitude, t.longitude, t.altitudeMetres);
        line(164, buffer, Colour::GREEN);
    } else {
        line(164, "Position: no current GPS fix", Colour::AMBER);
    }

    snprintf(buffer, sizeof(buffer), "V/H/HDG: %+.1f  %.1f  %.0f", t.verticalSpeedMps, t.horizontalSpeedMps,
             t.headingDegrees);
    line(182, buffer);
}
