#include "backlight_control.h"

#include "app_state.h"
#include "devices.h"
#include "screen_refresh.h"

namespace app {
namespace {
// Help pages light the keyboard fully so the key legends can be read.
constexpr uint8_t HELP_KEYBOARD_PERCENT = 100;

uint32_t msSinceUserActivity() {
    const uint32_t now = millis();
    return now >= state.lastUserActivityMs ? now - state.lastUserActivityMs : 0;
}
}

void applyBacklight() {
    display.setBrightnessPercent(backlight.effectiveScreenPercent());

    uint8_t keyboardPercent = backlight.keyboardPercent();
    if (state.webMode || (backlight.dimmed() && !isHelpPage(state.page))) {
        keyboardPercent = 0;
    } else if (isHelpPage(state.page)) {
        keyboardPercent = HELP_KEYBOARD_PERCENT;
    }
    keyboard.setBacklightPercent(keyboardPercent);
}

void noteUserActivity() {
    state.lastUserActivityMs = millis();
    if (backlight.setDimmed(false)) {
        applyBacklight();
    }
}

void updateAutoDim() {
    // Never dim while help is open.
    const bool shouldDim = !isHelpPage(state.page) && backlight.autoDimEnabled() &&
                           msSinceUserActivity() >= backlight.dimTimeoutMs();

    if (backlight.setDimmed(shouldDim)) {
        applyBacklight();
        forceDisplayRefresh();
    }
}
}
