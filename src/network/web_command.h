#pragma once

#include <Arduino.h>

// A control request from the dashboard, queued for the main loop to apply.
enum class WebCommandType : uint8_t {
    None,
    ToggleLogging,
    ToggleScan,
    PreviousFrequency,
    NextFrequency,
    ToggleFrequencySource,
    UsePresets,
    UseManualFrequency,
    SetCountry,
    SetManualFrequency,
    CycleScreenBrightness,
    CycleKeyboardBrightness,
    ToggleAutoDim,
    ToggleTouch,
    ResetCounters,
    SetWifi
};

struct WebCommand {
    WebCommandType type = WebCommandType::None;
    uint32_t frequencyHz = 0;
    char text[65] = "";   // country code or SSID
    char text2[65] = "";  // Wi-Fi password
};
