#pragma once

#include <Arduino.h>

struct FrequencyStatus {
    bool scanEnabled = false;
    bool locked = false;
    bool presetMode = true;
    bool manualMode = false;

    uint8_t presetIndex = 0;
    uint8_t presetCount = 0;
    uint8_t countryIndex = 0;
    uint8_t countryCount = 0;

    uint32_t currentFrequencyHz = 0;
    uint32_t manualFrequencyHz = 0;
    uint32_t bestFrequencyHz = 0;
    uint32_t scanDwellMs = 0;
    uint32_t scanStepHz = 0;
    uint32_t msOnFrequency = 0;

    int8_t lastRssiDbm = -127;
    int8_t bestRssiDbm = -127;

    char mode[16] = "Fixed";
    char sourceMode[12] = "Preset";
    char lockedSerial[12] = "";

    char currentCountry[8] = "UK";
    char currentSiteName[24] = "";
    char currentSiteCode[8] = "";
    char currentPresetLabel[40] = "";

    char bestCountry[8] = "";
    char bestSiteName[24] = "";
    char bestSiteCode[8] = "";
    char bestPresetLabel[40] = "";
};
