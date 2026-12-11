#include "key_commands.h"

#include <ctype.h>

#include "app_state.h"
#include "backlight_control.h"
#include "devices.h"
#include "page_navigation.h"
#include "screen_refresh.h"
#include "tuning.h"
#include "web_mode.h"
#include "wifi_editor.h"

namespace app {
namespace {
constexpr char KEY_ESCAPE = 0x1B;
// B steps quickly through a short list, so ignore key bounce.
constexpr uint32_t BRIGHTNESS_KEY_DEBOUNCE_MS = 250;

uint32_t lastBrightnessKeyMs = 0;

// Q W E R T Y F O jump straight to a page.
bool pageForKey(char key, DisplayPage& page) {
    for (const HomeTile& tile : HOME_TILES) {
        if (tile.key[0] == key) {
            page = tile.page;
            return true;
        }
    }
    return false;
}

bool onPage(DisplayPage page) {
    return state.page == page && !isHelpPage(state.page);
}

void stepPage(int8_t direction) {
    closeHelp();
    if (state.page == DisplayPage::Home) {
        moveHomeSelection(direction);
    } else {
        goToPage(direction > 0 ? nextPage(state.page) : previousPage(state.page));
    }
}

void resetCounters() {
    state.counters = FrameCounters();
    sdLogger.resetSessionCounter();
}

// Returns false when the key needs no screen refresh afterwards (it has
// already redrawn, or switched to a screen of its own).
bool handleCommandKey(char key) {
    DisplayPage page;
    if (pageForKey(key, page)) {
        closeHelp();
        goToPage(page);
        return true;
    }

    switch (key) {
        case 'H':
            closeHelp();
            openHome();
            break;

        // Context keys: only act on the page that shows the setting.
        case 'N':
        case 'C':
            if (onPage(DisplayPage::Online)) {
                beginWifiEdit(key == 'N' ? WifiTextEditor::Field::Ssid : WifiTextEditor::Field::Password);
                return false;
            }
            break;

        case 'G':
            if (onPage(DisplayPage::Settings)) {
                frequencyManager.selectNextCountry();
                applyFrequencyChange(frequencyManager.currentFrequencyHz());
                return false;
            }
            break;

        case 'V':
            if (onPage(DisplayPage::Frequency) || onPage(DisplayPage::Settings)) {
                frequencyManager.toggleSourceMode();
                applyFrequencyChange(frequencyManager.currentFrequencyHz());
                return false;
            }
            break;

        // Global actions.
        case 'B':
            if (millis() - lastBrightnessKeyMs >= BRIGHTNESS_KEY_DEBOUNCE_MS) {
                lastBrightnessKeyMs = millis();
                backlight.cycleScreen();
                applyBacklight();
            }
            break;

        case 'K':
            backlight.cycleKeyboard();
            applyBacklight();
            break;

        case 'P':
            backlight.toggleAutoDim();
            applyBacklight();
            break;

        case 'D':
            state.touchEnabled = !state.touchEnabled;
            break;

        case 'M':
            enterWebMode();
            return false;

        case 'L':
            sdLogger.toggleEnabled();
            break;

        case 'A':
            resetCounters();
            break;

        case 'S':
            frequencyManager.toggleScan();
            applyFrequencyChange(frequencyManager.currentFrequencyHz());
            return false;

        case 'Z':
            applyFrequencyChange(frequencyManager.selectPreviousPreset());
            return false;

        case 'X':
            applyFrequencyChange(frequencyManager.selectNextPreset());
            return false;

        // Page left/right on the keys around U and I.
        case 'I': case '.': case '>': case ']':
            stepPage(1);
            break;

        case 'U': case ',': case '<': case '[':
            stepPage(-1);
            break;

        default:
            break;
    }
    return true;
}
}

void handleKey(char key) {
    if (key == 0) {
        return;
    }

    noteUserActivity();

    if (wifiEditor.active()) {
        handleWifiEditKey(key);
        return;
    }

    if (key == ' ') {
        advanceHelpCycle();
    } else if ((key == '\r' || key == '\n') && state.page == DisplayPage::Home) {
        selectHomeTile(state.homeSelection);
    } else if (key == KEY_ESCAPE) {
        closeHelp();
        openHome();
    } else if (!handleCommandKey(static_cast<char>(toupper(static_cast<unsigned char>(key))))) {
        return;
    }

    forceDisplayRefresh();
}

}
