#include "serial_report.h"

#include "../config/debug_config.h"
#include "../config/version.h"
#include "app_state.h"
#include "devices.h"

namespace app {
namespace {
double tunedMhz() {
    return receiver.frequencyHz() / 1000000.0;
}

void printFrameSummary(const SondeTelemetry& t, const LoggerStatus& log) {
    const NavigationInfo& nav = state.navigation;
    const bool gps = state.sonde.gpsUsable;

    Serial.printf("RS41 %s frame=%u rssi=%d peak=%d gps=%s", t.serial, t.frameNumber, t.rssiDbm,
                  state.counters.peakRssiDbm, gps ? "yes" : "no");
    if (gps) {
        Serial.printf(" lat=%.6f lon=%.6f alt=%.1fm sats=%u", t.latitude, t.longitude, t.altitudeMetres,
                      t.satellites);
    }
    if (nav.navValid) {
        Serial.printf(" range=%.0fm brg=%.0f", nav.distanceMetres, nav.bearingDegrees);
    }
    Serial.printf(" log=%s freq=%.3fMHz ok=%lu gps=%lu bad=%lu\n",
                  log.enabled ? (log.lastWriteOk ? "ok" : "on") : "off", tunedMhz(),
                  static_cast<unsigned long>(state.counters.validFrames),
                  static_cast<unsigned long>(state.counters.gpsFrames),
                  static_cast<unsigned long>(state.counters.rejectedFrames));
}

void printNavigationDetail(const NavigationInfo& nav) {
    if (!nav.localFixValid) {
        Serial.printf("Local GPS:      waiting  sats=%u  age=%lu ms\n", nav.localSatellites,
                      static_cast<unsigned long>(nav.localFixAgeMs));
        return;
    }

    Serial.printf("Local GPS:      %.6f, %.6f  alt=%.1f m  sats=%u  hdop=%.1f\n", nav.localLatitude,
                  nav.localLongitude, nav.localAltitudeMetres, nav.localSatellites, nav.localHdop);

    if (nav.navValid) {
        Serial.printf("Navigation:     range=%.1f m  bearing=%.1f deg  elev=%+.1f deg  line=%.1f m\n",
                      nav.distanceMetres, nav.bearingDegrees, nav.elevationDegrees, nav.straightLineMetres);
    } else {
        Serial.println("Navigation:     waiting for local and sonde GPS fixes");
    }
}

void printFrameDetail(const SondeTelemetry& t, const LoggerStatus& log) {
    const bool gps = state.sonde.gpsUsable;

    Serial.println();
    Serial.println(gps ? "========== RS41 FRAME VALID ==========" : "====== RS41 VALID - GPS NOT FIXED ====");
    Serial.printf("Serial:         %s\n", t.serial);
    Serial.printf("Frame:          %u\n", t.frameNumber);
    Serial.printf("RSSI:           %d dBm\n", t.rssiDbm);
    Serial.printf("Peak RSSI:      %d dBm\n", state.counters.peakRssiDbm);
    Serial.printf("FEC corrected:  %u byte(s)\n", t.correctedErrors);
    Serial.printf("GPS1:           seen=%s crc=%s\n", t.gps1BlockSeen ? "yes" : "no", t.gps1CrcValid ? "OK" : "NO");
    Serial.printf("GPS3:           seen=%s crc=%s sats=%u sAcc=%.1f pDOP=%.1f\n", t.gps3BlockSeen ? "yes" : "no",
                  t.gps3CrcValid ? "OK" : "NO", t.satellites, t.speedAccuracyMps, t.positionDop);

    if (t.gpsTimeValid) {
        Serial.printf("GPS week:       %u\n", t.gpsWeek);
        Serial.printf("GPS TOW:        %lu ms\n", static_cast<unsigned long>(t.gpsTowMs));
    } else {
        Serial.printf("GPS time:       not valid yet  week=%u tow=%lu\n", t.gpsWeek,
                      static_cast<unsigned long>(t.gpsTowMs));
    }

    if (gps) {
        Serial.printf("Latitude:       %.6f\n", t.latitude);
        Serial.printf("Longitude:      %.6f\n", t.longitude);
        Serial.printf("Altitude:       %.2f m\n", t.altitudeMetres);
        Serial.printf("Horizontal:     %.2f m/s\n", t.horizontalSpeedMps);
        Serial.printf("Vertical:       %+.2f m/s\n", t.verticalSpeedMps);
        Serial.printf("Heading:        %.1f deg\n", t.headingDegrees);
    } else {
        Serial.println("Position:       ignored until GPS3 CRC OK and sats >= 4");
        Serial.print("GPS3 raw:       ");
        for (uint8_t i = 0; i < t.gps3RawLength; ++i) {
            Serial.printf(i + 1 < t.gps3RawLength ? "%02X " : "%02X", t.gps3Raw[i]);
        }
        Serial.println();
    }

    printNavigationDetail(state.navigation);

    Serial.printf("SD logging:     available=%u enabled=%u frames=%lu last=%s file=%s\n", log.available ? 1 : 0,
                  log.enabled ? 1 : 0, static_cast<unsigned long>(log.framesLogged),
                  log.lastWriteOk ? "OK" : "not written", log.activePath[0] ? log.activePath : "--");
    if (log.lastError[0] != '\0') {
        Serial.printf("SD error:       %s\n", log.lastError);
    }

    Serial.printf("Frequency:      %.3f MHz\n", tunedMhz());
    Serial.printf("Counters:       valid=%lu gps=%lu rejected=%lu\n",
                  static_cast<unsigned long>(state.counters.validFrames),
                  static_cast<unsigned long>(state.counters.gpsFrames),
                  static_cast<unsigned long>(state.counters.rejectedFrames));
    Serial.println("======================================");
    Serial.println();
}
}

void printStartupBanner() {
    Serial.println();
    Serial.println("========================================");
    Serial.printf(" %s %s - Country presets/Web controls build\n", VersionInfo::APP_NAME, VersionInfo::VERSION);
    Serial.println("========================================");
    Serial.println("Press SPACE on the T-Deck keyboard to start.");
    Serial.println("After startup, Home appears. SPACE cycles Help -> Icons -> About -> close.");
    Serial.println("Pages: Q/W/E/R/T/Y/F/O or touch Home tiles. Y opens Settings. H returns Home.");
    Serial.println("Touch: Home tiles, Web/Home/Info bar. N/C Wi-Fi, G country, V source.");
    Serial.println();
}

void printFrameReport() {
    const LoggerStatus log = sdLogger.status();
    if (DebugConfig::LOG_FRAME_DETAIL) {
        printFrameDetail(state.sonde.telemetry, log);
    } else if (DebugConfig::LOG_FRAME_SUMMARY) {
        printFrameSummary(state.sonde.telemetry, log);
    }
}

void printDecodeReject(const Rs41DecodeResult& result) {
    if (!DebugConfig::LOG_DECODE_REJECTS) {
        return;
    }
    Serial.printf("DECODE REJECTED: %s  RSSI=%d dBm  valid=%lu gps=%lu rejected=%lu\n",
                  rs41StatusText(result.status), result.telemetry.rssiDbm,
                  static_cast<unsigned long>(state.counters.validFrames),
                  static_cast<unsigned long>(state.counters.gpsFrames),
                  static_cast<unsigned long>(state.counters.rejectedFrames));
}

void printPredictionUpdate() {
    const PredictionInfo& p = prediction.info();
    if (!DebugConfig::LOG_PREDICTION_UPDATES || !p.configured) {
        return;
    }

    Serial.printf("SondeHub prediction: %s", p.status);
    if (p.available) {
        Serial.printf("  target=%.6f,%.6f source=%s time=%s", p.latitude, p.longitude, p.source, p.predictionTime);
        if (p.targetNavValid) {
            Serial.printf(" range=%.1f m bearing=%.1f", p.targetRangeMetres, p.targetBearingDegrees);
        }
    }
    Serial.println();
}

}
