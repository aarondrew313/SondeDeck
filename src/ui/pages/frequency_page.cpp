#include "pages.h"

#include "../../config/frequency_presets.h"
#include "../draw.h"
#include "../format.h"

using namespace Draw;

void drawFrequencyPage(const PageContext& context) {
    const FrequencyStatus& freq = context.status.frequency;
    const bool locked = context.indicators.frequency.level == IndicatorLevel::Good;
    char buffer[96];
    char frequency[24];

    line(34, "RS41 Frequency", Colour::GREEN, 2);

    formatFrequency(frequency, sizeof(frequency), freq.currentFrequencyHz);
    line(60, frequency, Colour::WHITE, 2);

    snprintf(buffer, sizeof(buffer), "%s  %s", freq.country, freq.sourceMode);
    fieldText(10, 84, 300, 13, buffer, Colour::GREY);

    snprintf(buffer, sizeof(buffer), "%s %s", freq.siteName, freq.siteCode);
    fieldText(10, 102, 300, 13, buffer, Colour::GREEN);

    snprintf(buffer, sizeof(buffer), "State:  %-9s  Scan %s",
             locked ? "Locked" : (freq.scanEnabled ? "Scanning" : "Fixed"), freq.scanEnabled ? "ON" : "OFF");
    fieldText(10, 124, 300, 13, buffer,
              locked ? Colour::GREEN : (freq.scanEnabled ? Colour::AMBER : Colour::GREY));

    if (freq.presetMode) {
        snprintf(buffer, sizeof(buffer), "Preset: %u/%u for %s", static_cast<unsigned>(freq.presetIndex + 1),
                 static_cast<unsigned>(freq.presetCount), freq.country);
    } else {
        snprintf(buffer, sizeof(buffer), "Manual: %.1f-%.1fMHz step %.1f",
                 FrequencyPresets::MANUAL_MIN_HZ / 1000000.0, FrequencyPresets::MANUAL_MAX_HZ / 1000000.0,
                 freq.scanStepHz / 1000000.0);
    }
    line(144, buffer);

    if (locked) {
        const char* target = freq.lockedSerial[0] ? freq.lockedSerial
                           : sondeFrameLive(context.status) ? "RS41 frame"
                                                            : "RS41";
        snprintf(buffer, sizeof(buffer), "Locked: %s", target);
        line(162, buffer, Colour::GREEN);
    } else if (freq.scanEnabled) {
        snprintf(buffer, sizeof(buffer), "On freq: %.1fs  dwell %.1fs", freq.msOnFrequency / 1000.0,
                 freq.scanDwellMs / 1000.0);
        line(162, buffer, Colour::AMBER);
    } else {
        blankLine(162);
    }

    if (freq.bestFrequencyHz != 0 && freq.bestRssiDbm > -127) {
        char best[24];
        formatFrequency(best, sizeof(best), freq.bestFrequencyHz);
        snprintf(buffer, sizeof(buffer), "Best: %s %s %d dBm", best, freq.bestPresetLabel, freq.bestRssiDbm);
        fieldText(10, 180, 300, 13, buffer, Colour::GREY);
    } else {
        blankLine(180);
    }

    fieldText(10, 192, 300, 13, "Z/X freq  S scan  V source", Colour::GREY);
}
