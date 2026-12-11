#include "input_router.h"

#include "../ui/layout.h"
#include "app_state.h"
#include "backlight_control.h"
#include "devices.h"
#include "key_commands.h"
#include "page_navigation.h"
#include "screen_refresh.h"
#include "web_mode.h"
#include "wifi_editor.h"

namespace app {
namespace {
constexpr uint32_t TAP_DEBOUNCE_MS = 350;

// The keyboard reports a held key on every read; act on it once.
char lastKey = 0;
uint32_t lastTapMs = 0;
uint32_t touchSuppressedUntilMs = 0;

char readNewKey() {
    const char key = keyboard.readKey();
    if (key == lastKey) {
        return 0;
    }
    lastKey = key;
    return key;
}

void handleTrackballPress() {
    noteUserActivity();
    if (state.page == DisplayPage::Home) {
        selectHomeTile(state.homeSelection);
    } else {
        closeHelp();
        openHome();
    }
    forceDisplayRefresh();
}

void handleTap(int16_t x, int16_t y) {
    if (Layout::WEB_TOUCH_ZONE.contains(x, y)) {
        closeHelp();
        enterWebMode();
        return;
    }

    if (Layout::HOME_TOUCH_ZONE.contains(x, y)) {
        closeHelp();
        openHome();
    } else if (Layout::INFO_TOUCH_ZONE.contains(x, y)) {
        cycleInfoPages();
    } else if (state.page == DisplayPage::Home) {
        const int8_t tile = Layout::homeTileAt(x, y);
        if (tile < 0) {
            return;
        }
        selectHomeTile(static_cast<uint8_t>(tile));
    } else {
        return;
    }
    forceDisplayRefresh();
}

void handleTouch(const TouchEvent& event) {
    if (event.type == TouchEventType::None || !state.touchEnabled ||
        millis() < touchSuppressedUntilMs) {
        return;
    }

    // Any contact wakes the screen, but only a tap does anything.
    noteUserActivity();
    if (event.type != TouchEventType::Tap) {
        return;
    }

    const uint32_t now = millis();
    if (now - lastTapMs < TAP_DEBOUNCE_MS) {
        return;
    }
    lastTapMs = now;

    handleTap(event.x, event.y);
}

// While the Wi-Fi editor is open every key goes to it and touch is ignored.
void processWifiEditInput() {
    const char key = readNewKey();
    if (key != 0) {
        handleWifiEditKey(key);
    }

    if (trackball.pressed()) {
        saveWifiEdit();
        return;
    }

    touch.poll();

    while (Serial.available() > 0) {
        handleWifiEditKey(static_cast<char>(Serial.read()));
    }
}
}

void resetKeyRepeat(char assumedHeldKey) {
    lastKey = assumedHeldKey;
}

void suppressTouch(uint32_t durationMs) {
    touchSuppressedUntilMs = millis() + durationMs;
    lastTapMs = millis();
}

void processInput() {
    if (wifiEditor.active()) {
        processWifiEditInput();
        return;
    }

    const char key = readNewKey();
    if (key != 0) {
        handleKey(key);
    }

    if (trackball.pressed()) {
        handleTrackballPress();
    }

    handleTouch(touch.poll());

    // Serial input mirrors the keyboard, which helps when testing on a desk.
    while (Serial.available() > 0) {
        handleKey(static_cast<char>(Serial.read()));
    }
}

}
