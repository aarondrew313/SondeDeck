#pragma once

#include <Arduino.h>

namespace FrequencyPresets {
struct Preset {
    const char* country;
    uint32_t frequencyHz;
    const char* siteName;
    const char* siteCode;
};

constexpr const char* DEFAULT_COUNTRY = "UK";
constexpr uint32_t DEFAULT_FREQUENCY_HZ = 405700000UL;

constexpr uint32_t MANUAL_DEFAULT_HZ = 405700000UL;
constexpr uint32_t MANUAL_MIN_HZ     = 400000000UL;
constexpr uint32_t MANUAL_MAX_HZ     = 406000000UL;
constexpr uint32_t MANUAL_STEP_HZ    = 100000UL;

constexpr uint32_t SCAN_DWELL_MS = 2500;

// Launch sites. Keep sorted by country, then by frequency within a country.
// Only presets for the selected country are stepped through or scanned.
constexpr Preset PRESETS[] = {
    {"FR",  404000000UL, "Brest",            "07110"},
    {"IRE", 400500000UL, "Valentia",         "03953"},

    {"UK",  401100000UL, "MOD Shoeburyness", "03693"},
    {"UK",  403400000UL, "Castor Bay",       "03918"},
    {"UK",  403700000UL, "Larkhill",         "03743"},
    {"UK",  404000000UL, "Reading Uni",      "-92"},
    {"UK",  404100000UL, "MOD Aberporth",    "03502"},
    {"UK",  404400000UL, "MOD South Uist",   "03023"},
    {"UK",  404500000UL, "Cardington",       "03559"},
    {"UK",  405100000UL, "MOD Eskmeals",     "-81"},
    {"UK",  405100000UL, "Albemarle",        "03238"},
    {"UK",  405500000UL, "Watnall",          "03354"},
    {"UK",  405700000UL, "Camborne",         "03808"},
    {"UK",  405800000UL, "Herstmonceux",     "03882"}
};

// Every country used above, in the order the G key cycles through them.
constexpr const char* COUNTRIES[] = {
    "FR",
    "IRE",
    "UK"
};

constexpr uint8_t PRESET_COUNT = sizeof(PRESETS) / sizeof(PRESETS[0]);
constexpr uint8_t COUNTRY_COUNT = sizeof(COUNTRIES) / sizeof(COUNTRIES[0]);
}
