#pragma once

#include <stdint.h>

enum class DisplayPage : uint8_t {
    Home,
    Overview,
    Sonde,
    Recovery,
    LocalGps,
    Logging,
    Settings,
    Frequency,
    Online,
    Help,
    HelpIcons,
    About
};

struct HomeTile {
    DisplayPage page;
    const char* label;
    const char* key;
};

// The eight Home tiles, in grid order. U/I paging follows the same order.
constexpr HomeTile HOME_TILES[] = {
    {DisplayPage::Overview,  "Overview",  "Q"},
    {DisplayPage::Sonde,     "Sonde",     "W"},
    {DisplayPage::Recovery,  "Recovery",  "E"},
    {DisplayPage::LocalGps,  "Local GPS", "R"},
    {DisplayPage::Logging,   "Logging",   "T"},
    {DisplayPage::Settings,  "Settings",  "Y"},
    {DisplayPage::Frequency, "Frequency", "F"},
    {DisplayPage::Online,    "Online",    "O"},
};
constexpr uint8_t HOME_TILE_COUNT = sizeof(HOME_TILES) / sizeof(HOME_TILES[0]);

inline int8_t homeTileIndex(DisplayPage page) {
    for (uint8_t i = 0; i < HOME_TILE_COUNT; ++i) {
        if (HOME_TILES[i].page == page) {
            return static_cast<int8_t>(i);
        }
    }
    return -1;
}

inline bool isHelpPage(DisplayPage page) {
    return page == DisplayPage::Help || page == DisplayPage::HelpIcons || page == DisplayPage::About;
}

// Next/previous main page, wrapping. Home steps into the list; help pages
// step back to Home.
inline DisplayPage nextPage(DisplayPage page) {
    if (page == DisplayPage::Home) {
        return HOME_TILES[0].page;
    }
    const int8_t index = homeTileIndex(page);
    return index < 0 ? DisplayPage::Home : HOME_TILES[(index + 1) % HOME_TILE_COUNT].page;
}

inline DisplayPage previousPage(DisplayPage page) {
    if (page == DisplayPage::Home) {
        return HOME_TILES[HOME_TILE_COUNT - 1].page;
    }
    const int8_t index = homeTileIndex(page);
    return index < 0 ? DisplayPage::Home
                     : HOME_TILES[(index + HOME_TILE_COUNT - 1) % HOME_TILE_COUNT].page;
}

const char* pageTitle(DisplayPage page);
