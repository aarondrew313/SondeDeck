#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "../models/network_status.h"

// Station-mode Wi-Fi with credentials stored in NVS. Retries every 30 s while
// disconnected. An empty SSID turns Wi-Fi off.
class WifiConnection {
public:
    void begin();
    void update();

    bool connected() const;
    const char* ssid() const { return ssid_; }
    const char* password() const { return password_; }

    void setCredentials(const char* ssid, const char* password);
    NetworkStatus status() const;

private:
    void loadCredentials();
    void applyCredentials();
    void connect();

    Preferences preferences_;
    bool preferencesOpen_ = false;
    bool configured_ = false;
    uint32_t lastAttemptMs_ = 0;

    char ssid_[33] = "";
    char password_[65] = "";
};
