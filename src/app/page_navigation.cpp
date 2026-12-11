#include "page_navigation.h"

#include "app_state.h"
#include "backlight_control.h"

namespace app {
namespace {
void openHelpFrom(DisplayPage current) {
    state.pageBeforeHelp = current;
    state.page = DisplayPage::Help;
}

// Help -> Icons -> About, then `afterAbout`.
void stepHelpPages(DisplayPage afterAbout) {
    switch (state.page) {
        case DisplayPage::Help:      state.page = DisplayPage::HelpIcons; break;
        case DisplayPage::HelpIcons: state.page = DisplayPage::About; break;
        case DisplayPage::About:     state.page = afterAbout; break;
        default:                     openHelpFrom(state.page); break;
    }
    applyBacklight();
}
}

void goToPage(DisplayPage page) {
    state.page = page;

    const int8_t tile = homeTileIndex(page);
    if (tile >= 0) {
        state.homeSelection = static_cast<uint8_t>(tile);
    }
    if (!isHelpPage(page)) {
        applyBacklight();
    }
}

void openHome() {
    state.page = DisplayPage::Home;
    applyBacklight();
}

void selectHomeTile(uint8_t index) {
    if (index >= HOME_TILE_COUNT) {
        index = 0;
    }
    state.homeSelection = index;
    goToPage(HOME_TILES[index].page);
}

void moveHomeSelection(int8_t delta) {
    state.homeSelection = static_cast<uint8_t>((state.homeSelection + HOME_TILE_COUNT + delta) % HOME_TILE_COUNT);
}

void advanceHelpCycle() {
    stepHelpPages(state.pageBeforeHelp);
}

void cycleInfoPages() {
    stepHelpPages(DisplayPage::Help);
}

void closeHelp() {
    if (isHelpPage(state.page)) {
        state.page = state.pageBeforeHelp;
    }
    applyBacklight();
}

}
