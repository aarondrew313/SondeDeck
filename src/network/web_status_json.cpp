#include "web_status_json.h"

#include "../config/frequency_presets.h"
#include "../config/version.h"
#include "../models/status_indicators.h"
#include "json_writer.h"

namespace {
void writeIndicators(JsonWriter& json, const StatusIndicators& indicators) {
    const struct {
        const char* key;
        const Indicator& indicator;
    } entries[] = {
        {"gps", indicators.localGps},       {"sonde", indicators.sonde},
        {"recovery", indicators.recovery},  {"logging", indicators.logging},
        {"frequency", indicators.frequency}, {"online", indicators.online},
    };

    json.beginObject("status");
    for (const auto& entry : entries) {
        json.add(entry.key, entry.indicator.code);
    }
    json.endObject();

    json.beginObject("status_level");
    for (const auto& entry : entries) {
        json.add(entry.key, indicatorLevelName(entry.indicator.level));
    }
    json.endObject();
}

void writeSonde(JsonWriter& json, const SondeState& sonde, const AppStatus& status) {
    const SondeTelemetry& t = sonde.telemetry;
    const bool position = sonde.heard && sonde.gpsUsable;

    json.beginObject("sonde");
    json.add("heard", sonde.heard);
    json.add("gps", sonde.gpsUsable);
    json.add("serial", sonde.heard ? t.serial : "");
    if (sonde.heard) {
        json.add("frame", static_cast<unsigned>(t.frameNumber));
        json.add("rssi_dbm", static_cast<int>(t.rssiDbm));
    } else {
        json.addNull("frame");
        json.addNull("rssi_dbm");
    }
    json.add("peak_rssi_dbm", static_cast<int>(status.counters.peakRssiDbm));
    if (sonde.heard) {
        json.add("last_seen_ms", static_cast<unsigned long>(status.msSinceLastFrame));
    } else {
        json.addNull("last_seen_ms");
    }
    json.addNumber("lat", position ? t.latitude : NAN, 6);
    json.addNumber("lon", position ? t.longitude : NAN, 6);
    json.addNumber("alt_m", position ? t.altitudeMetres : NAN, 1);
    if (sonde.heard) {
        json.add("sats", static_cast<unsigned>(t.satellites));
    } else {
        json.addNull("sats");
    }
    json.endObject();
}

void writeNavigation(JsonWriter& json, const NavigationInfo& nav, const AppStatus& status, bool recoveryReady) {
    const bool fix = nav.localFixValid;

    json.beginObject("local");
    json.add("fix", fix);
    json.add("chars", static_cast<unsigned long>(status.localGps.charsProcessed));
    json.add("sats", static_cast<unsigned>(nav.localSatellites));
    json.addNumber("hdop", nav.localHdop, 1);
    json.addNumber("lat", fix ? nav.localLatitude : NAN, 6);
    json.addNumber("lon", fix ? nav.localLongitude : NAN, 6);
    json.addNumber("alt_m", fix ? nav.localAltitudeMetres : NAN, 1);
    json.endObject();

    json.beginObject("recovery");
    json.add("ready", recoveryReady);
    json.addNumber("range_m", nav.navValid ? nav.distanceMetres : NAN, 1);
    json.addNumber("bearing_deg", nav.navValid ? nav.bearingDegrees : NAN, 1);
    json.addNumber("elevation_deg", nav.navValid ? nav.elevationDegrees : NAN, 1);
    json.addNumber("line_m", nav.navValid ? nav.straightLineMetres : NAN, 1);
    json.endObject();
}

void writeFrequency(JsonWriter& json, const FrequencyStatus& freq, bool locked) {
    json.beginObject("frequency");
    json.addNumber("mhz", freq.currentFrequencyHz / 1000000.0, 3);
    json.addNumber("manual_mhz", freq.manualFrequencyHz / 1000000.0, 1);
    json.add("country", freq.country);
    json.add("site_name", freq.siteName);
    json.add("site_code", freq.siteCode);
    json.add("site", freq.presetLabel);
    json.add("source", freq.sourceMode);
    json.add("preset_mode", freq.presetMode);
    json.add("preset_index", static_cast<unsigned>(freq.presetIndex));
    json.add("preset_count", static_cast<unsigned>(freq.presetCount));
    json.add("scan", freq.scanEnabled);
    json.add("locked", locked);
    json.beginArray("countries");
    for (const char* country : FrequencyPresets::COUNTRIES) {
        json.addString(country);
    }
    json.endArray();
    json.endObject();
}
}

String buildStatusJson(const SondeState& sonde, const NavigationInfo& navigation, const AppStatus& status) {
    const StatusIndicators indicators = computeStatusIndicators(status);

    String out;
    out.reserve(3800);
    JsonWriter json(out);

    json.beginObject();
    json.add("version", VersionInfo::VERSION);
    writeIndicators(json, indicators);
    writeSonde(json, sonde, status);
    writeNavigation(json, navigation, status, indicators.recovery.level == IndicatorLevel::Good);

    json.beginObject("battery");
    json.add("percent", status.battery.percent);
    json.addNumber("voltage", status.battery.voltage, 2);
    json.add("external", status.battery.externalPowerLikely);
    json.endObject();

    writeFrequency(json, status.frequency, indicators.frequency.level == IndicatorLevel::Good);

    json.beginObject("logging");
    json.add("available", status.logger.available);
    json.add("enabled", status.logger.enabled);
    json.add("frames", static_cast<unsigned long>(status.logger.framesLogged));
    json.endObject();

    json.beginObject("network");
    json.add("configured", status.network.configured);
    json.add("connected", status.network.connected);
    json.add("status", status.network.status);
    json.add("ssid", status.network.ssid);
    json.add("ip", status.network.ipAddress);
    json.endObject();

    json.beginObject("settings");
    json.add("screen_brightness", static_cast<unsigned>(status.settings.screenBrightnessPercent));
    json.add("keyboard_brightness", static_cast<unsigned>(status.settings.keyboardBrightnessPercent));
    json.add("touch_enabled", status.settings.touchEnabled);
    json.add("auto_dim", status.settings.autoDimEnabled);
    json.endObject();

    json.endObject();
    return out;
}
