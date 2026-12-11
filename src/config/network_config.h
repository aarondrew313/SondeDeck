#pragma once

#include <Arduino.h>

namespace NetworkConfig {
// Fallback credentials used only when none have been saved from the device.
// Leave the SSID blank to keep Wi-Fi off, and never commit real credentials.
constexpr const char* DEFAULT_WIFI_SSID = "";
constexpr const char* DEFAULT_WIFI_PASSWORD = "";

constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 30000;

// SondeHub predictions are read-only: nothing is ever uploaded.
constexpr const char* SONDEHUB_PREDICTIONS_URL =
    "https://api.v2.sondehub.org/predictions";

constexpr uint32_t SONDEHUB_POLL_AFTER_SUCCESS_MS = 60000;
constexpr uint32_t SONDEHUB_POLL_AFTER_FAILURE_MS = 30000;
}
