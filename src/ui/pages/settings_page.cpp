#include "pages.h"

#include "../draw.h"

using namespace Draw;

void drawSettingsPage(const PageContext& context) {
    const DeviceSettings& settings = context.status.settings;
    const FrequencyStatus& freq = context.status.frequency;
    const bool touchOn = settings.touchAvailable && settings.touchEnabled;
    char buffer[96];

    fieldText(10, 34, 300, 18, "Display", Colour::GREEN, 2);

    snprintf(buffer, sizeof(buffer), "Brightness: %-3u%%  B cycle", settings.screenBrightnessPercent);
    fieldText(10, 60, 300, 13, buffer);

    snprintf(buffer, sizeof(buffer), "Auto dim:   %s  P toggle", settings.autoDimEnabled ? "ON " : "OFF");
    fieldText(10, 78, 300, 13, buffer);

    fieldText(10, 102, 300, 18, "Input", Colour::GREEN, 2);

    snprintf(buffer, sizeof(buffer), "Keys:       %-3u%%  K cycle", settings.keyboardBrightnessPercent);
    fieldText(10, 128, 300, 13, buffer);

    snprintf(buffer, sizeof(buffer), "Touch:      %s  D toggle", touchOn ? "ON " : "OFF");
    fieldText(10, 146, 300, 13, buffer, touchOn ? Colour::GREEN : Colour::AMBER);

    fieldText(10, 166, 300, 18, "Radio", Colour::GREEN, 2);

    snprintf(buffer, sizeof(buffer), "Country:   %-3s  G cycle", freq.country);
    fieldText(10, 190, 300, 13, buffer);

    snprintf(buffer, sizeof(buffer), "Freq mode: %-8s  V toggle", freq.sourceMode);
    fieldText(10, 204, 300, 10, buffer, Colour::GREY);
}
