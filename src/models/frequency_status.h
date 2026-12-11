#pragma once

#include <Arduino.h>

struct FrequencyStatus {
    bool scanEnabled = false;
    bool locked = false;
    bool presetMode = true;

    // Position of the current preset within the selected country.
    uint8_t presetIndex = 0;
    uint8_t presetCount = 0;

    uint32_t currentFrequencyHz = 0;
    uint32_t manualFrequencyHz = 0;
    uint32_t msOnFrequency = 0;
    uint32_t scanDwellMs = 0;
    uint32_t scanStepHz = 0;

    uint32_t bestFrequencyHz = 0;
    int8_t bestRssiDbm = -127;
    char bestPresetLabel[40] = "";

    char mode[16] = "Fixed";
    char sourceMode[12] = "Preset";
    char lockedSerial[12] = "";

    char country[8] = "UK";
    char siteName[24] = "";
    char siteCode[8] = "";
    char presetLabel[40] = "";
};
