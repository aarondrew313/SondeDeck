#pragma once

#include <Arduino.h>

struct NetworkStatus {
    bool configured = false;
    bool connected = false;
    int32_t rssiDbm = 0;

    char ssid[33] = "";
    char ipAddress[20] = "";
    char status[32] = "";
};
