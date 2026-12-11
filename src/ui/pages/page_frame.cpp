#include "pages.h"

#include "../draw.h"
#include "../layout.h"

using namespace Draw;

uint16_t indicatorColour(IndicatorLevel level) {
    switch (level) {
        case IndicatorLevel::Good:    return Colour::GREEN;
        case IndicatorLevel::Partial: return Colour::AMBER;
        case IndicatorLevel::Missing: return Colour::RED;
        case IndicatorLevel::None:    break;
    }
    return Colour::GREY;
}

namespace {
void drawIndicator(int16_t x, int16_t width, const Indicator& indicator) {
    statusCode(x, 6, width, indicator.code, indicatorColour(indicator.level));
}

void drawBattery(const BatteryState& battery) {
    char text[12];
    if (battery.percent < 0) {
        snprintf(text, sizeof(text), "--%%");
    } else {
        snprintf(text, sizeof(text), "%d%%", battery.percent);
    }
    rightFieldText(Screen::WIDTH - 6, 6, 28, 13, text, batteryColour(battery.percent), 1);

    static int drawnPercent = -999;
    static bool drawnExternal = false;

    if (fullRedraw() || drawnPercent != battery.percent || drawnExternal != battery.externalPowerLikely) {
        clearField(262, 4, 30, 16);
        batteryIcon(266, 6, battery);
        drawnPercent = battery.percent;
        drawnExternal = battery.externalPowerLikely;
    }
}
}

void drawTopBar(DisplayPage page, const AppStatus& status, const StatusIndicators& indicators) {
    if (fullRedraw()) {
        clearField(0, 0, Screen::WIDTH, 25);
        tft().drawFastHLine(0, 24, Screen::WIDTH, Colour::GREEN);
    }

    fieldText(6, 6, 88, 13, pageTitle(page), Colour::GREEN, 1);

    // One slot for each Home tile that has a status dot.
    drawIndicator(96, 28, indicators.localGps);
    drawIndicator(126, 24, indicators.sonde);
    drawIndicator(152, 24, indicators.recovery);
    drawIndicator(178, 30, indicators.logging);
    drawIndicator(210, 30, indicators.frequency);
    drawIndicator(240, 26, indicators.online);

    drawBattery(status.battery);
}

void drawFooter() {
    if (!fullRedraw()) {
        return;
    }

    clearField(0, Layout::FOOTER_TOP, Screen::WIDTH, 25);
    tft().drawFastHLine(0, Layout::FOOTER_TOP, Screen::WIDTH, Colour::GREY);

    const struct {
        Layout::Rect rect;
        const char* label;
    } buttons[] = {
        {Layout::WEB_BUTTON, "Web"},
        {Layout::HOME_BUTTON, "Home"},
        {Layout::INFO_BUTTON, "Info"},
    };

    for (const auto& button : buttons) {
        const Layout::Rect& r = button.rect;
        tft().drawRoundRect(r.x, r.y, r.w, r.h, 4, Colour::GREEN);
        centreTextInRect(r.x, r.y + 2, r.w, r.h - 4, button.label, Colour::GREEN, 1);
    }
}
