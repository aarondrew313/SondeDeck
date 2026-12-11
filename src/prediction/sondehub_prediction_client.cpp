#include "sondehub_prediction_client.h"

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include "../config/network_config.h"
#include "../config/version.h"
#include "../navigation/geo_math.h"
#include "../util/text.h"
#include "json_scan.h"

void SondeHubPredictionClient::begin() {
    info_ = PredictionInfo();
    lastRequestOk_ = false;
    setStatus("waiting for Wi-Fi");
}

void SondeHubPredictionClient::update(const SondeState& sonde, bool wifiConnected,
                                      const NavigationInfo& navigation) {
    if (!sonde.gpsUsable) {
        setStatus("waiting for sonde GPS");
        return;
    }
    if (!wifiConnected) {
        setStatus("waiting for Wi-Fi");
        return;
    }

    const uint32_t interval = lastRequestOk_ ? NetworkConfig::SONDEHUB_POLL_AFTER_SUCCESS_MS
                                             : NetworkConfig::SONDEHUB_POLL_AFTER_FAILURE_MS;

    if (lastAttemptMs_ != 0 && millis() - lastAttemptMs_ < interval) {
        updateTargetNavigation(navigation);
        return;
    }

    requestPrediction(sonde.telemetry.serial, navigation);
}

void SondeHubPredictionClient::requestPrediction(const char* serial, const NavigationInfo& navigation) {
    lastAttemptMs_ = millis();
    lastRequestOk_ = false;
    setStatus("requesting SondeHub");

    const String url = String(NetworkConfig::SONDEHUB_PREDICTIONS_URL) + "?vehicles=" + urlEncode(serial);

    // SondeHub data is public and read-only, so the certificate is not pinned.
    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    http.setConnectTimeout(2500);
    http.setTimeout(5000);
    http.setUserAgent(String(VersionInfo::APP_NAME) + "/" + VersionInfo::VERSION);

    if (!http.begin(client, url)) {
        setStatus("HTTP begin failed");
        return;
    }

    const int code = http.GET();
    if (code != 200) {
        http.end();
        char buffer[40];
        snprintf(buffer, sizeof(buffer), "SondeHub HTTP %d", code);
        setStatus(buffer);
        return;
    }

    const String response = http.getString();
    http.end();
    lastRequestOk_ = parseResponse(response, navigation);
}

// The reply is a list of prediction objects; only the first match is used.
bool SondeHubPredictionClient::parseResponse(const String& response, const NavigationInfo& navigation) {
    String json = response;
    json.trim();

    if (json.length() == 0 || json == "[]") {
        info_.available = false;
        setStatus("no SondeHub prediction");
        return false;
    }

    const double lat = JsonScan::rawValue(json, "latitude").toDouble();
    const double lon = JsonScan::rawValue(json, "longitude").toDouble();

    if (!GeoMath::isValidLatLon(lat, lon)) {
        info_.available = false;
        setStatus("invalid SondeHub lat/lon");
        return false;
    }

    info_.available = true;
    info_.latitude = lat;
    info_.longitude = lon;
    info_.landed = JsonScan::boolValue(json, "landed", false);
    copyText(info_.predictionTime, JsonScan::stringValue(json, "time").c_str());
    setStatus(info_.landed ? "SondeHub landed prediction" : "SondeHub prediction valid");

    updateTargetNavigation(navigation);
    return true;
}

void SondeHubPredictionClient::updateTargetNavigation(const NavigationInfo& navigation) {
    info_.targetNavValid = false;
    info_.targetRangeMetres = NAN;
    info_.targetBearingDegrees = NAN;

    if (!info_.available || !navigation.localFixValid ||
        !GeoMath::isValidLatLon(navigation.localLatitude, navigation.localLongitude) ||
        !GeoMath::isValidLatLon(info_.latitude, info_.longitude)) {
        return;
    }

    info_.targetRangeMetres = GeoMath::distanceMetres(navigation.localLatitude, navigation.localLongitude,
                                                      info_.latitude, info_.longitude);
    info_.targetBearingDegrees = GeoMath::bearingDegrees(navigation.localLatitude, navigation.localLongitude,
                                                         info_.latitude, info_.longitude);
    info_.targetNavValid = isfinite(info_.targetRangeMetres) && isfinite(info_.targetBearingDegrees);
}

void SondeHubPredictionClient::setStatus(const char* status) {
    copyText(info_.status, status);
}
