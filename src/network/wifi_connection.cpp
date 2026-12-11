#include "wifi_connection.h"

#include <WiFi.h>

#include "../config/network_config.h"
#include "../util/text.h"

namespace {
const char* describeWifiStatus(wl_status_t status) {
    switch (status) {
        case WL_CONNECTED:       return "connected";
        case WL_NO_SSID_AVAIL:   return "SSID not found";
        case WL_CONNECT_FAILED:  return "connect failed";
        case WL_CONNECTION_LOST: return "connection lost";
        case WL_DISCONNECTED:    return "disconnected";
        case WL_IDLE_STATUS:     return "idle";
        default:                 return "connecting";
    }
}
}

void WifiConnection::begin() {
    if (!preferencesOpen_) {
        preferencesOpen_ = preferences_.begin("sondewifi", false);
    }
    loadCredentials();
    applyCredentials();
}

void WifiConnection::update() {
    if (configured_ && WiFi.status() != WL_CONNECTED &&
        millis() - lastAttemptMs_ >= NetworkConfig::WIFI_RETRY_INTERVAL_MS) {
        connect();
    }
}

bool WifiConnection::connected() const {
    return configured_ && WiFi.status() == WL_CONNECTED;
}

void WifiConnection::setCredentials(const char* ssid, const char* password) {
    copyText(ssid_, ssid);
    copyText(password_, password);

    if (preferencesOpen_) {
        preferences_.putString("ssid", ssid_);
        preferences_.putString("pass", password_);
    }
    applyCredentials();
}

void WifiConnection::applyCredentials() {
    configured_ = ssid_[0] != '\0';

    if (!configured_) {
        WiFi.disconnect(true, true);
        WiFi.mode(WIFI_OFF);
        return;
    }

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(true);
    connect();
}

NetworkStatus WifiConnection::status() const {
    NetworkStatus s;
    s.configured = configured_;
    s.connected = connected();
    copyText(s.ssid, ssid_);

    if (!configured_) {
        copyText(s.status, "not configured");
        return s;
    }

    const wl_status_t wifiStatus = WiFi.status();
    copyText(s.status, describeWifiStatus(wifiStatus));

    if (wifiStatus == WL_CONNECTED) {
        s.rssiDbm = WiFi.RSSI();
        const IPAddress ip = WiFi.localIP();
        snprintf(s.ipAddress, sizeof(s.ipAddress), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
    }
    return s;
}

// Saved credentials win; otherwise fall back to the compiled-in defaults.
void WifiConnection::loadCredentials() {
    if (preferencesOpen_) {
        const String storedSsid = preferences_.getString("ssid", "");
        if (storedSsid.length() > 0) {
            copyText(ssid_, storedSsid.c_str());
            copyText(password_, preferences_.getString("pass", "").c_str());
            return;
        }
    }

    copyText(ssid_, NetworkConfig::DEFAULT_WIFI_SSID);
    copyText(password_, NetworkConfig::DEFAULT_WIFI_PASSWORD);
}

void WifiConnection::connect() {
    lastAttemptMs_ = millis();
    WiFi.disconnect(false, true);
    delay(20);
    WiFi.begin(ssid_, password_);
}
