#include "pages.h"

#include "../draw.h"
#include "../layout.h"

using namespace Draw;

namespace {
struct DrawnTile {
    uint32_t generation = UINT32_MAX;
    bool selected = false;
    IndicatorLevel dot = IndicatorLevel::None;
};

DrawnTile drawnTiles[HOME_TILE_COUNT];

IndicatorLevel dotForPage(DisplayPage page, const StatusIndicators& indicators) {
    switch (page) {
        case DisplayPage::Overview:  return indicators.overview;
        case DisplayPage::Sonde:     return indicators.sonde.level;
        case DisplayPage::Recovery:  return indicators.recovery.level;
        // The local GPS dot has no amber state: either there is a fix or not.
        case DisplayPage::LocalGps:
            return indicators.localGps.level == IndicatorLevel::Good ? IndicatorLevel::Good
                                                                     : IndicatorLevel::Missing;
        case DisplayPage::Logging:   return indicators.logging.level;
        case DisplayPage::Frequency: return indicators.frequency.level;
        case DisplayPage::Online:    return indicators.online.level;
        default:                     return IndicatorLevel::None;
    }
}

void drawTile(uint8_t index, bool selected, IndicatorLevel dot) {
    DrawnTile& drawn = drawnTiles[index];
    if (!fullRedraw() && drawn.generation == screenGeneration() &&
        drawn.selected == selected && drawn.dot == dot) {
        return;
    }
    drawn.generation = screenGeneration();
    drawn.selected = selected;
    drawn.dot = dot;

    const Layout::Rect r = Layout::homeTileRect(index);
    const uint16_t outline = selected ? Colour::GREEN : Colour::DARK_GREY;
    const uint16_t text = selected ? Colour::GREEN : Colour::WHITE;

    tft().fillRect(r.x, r.y, r.w, r.h, Colour::BLACK);
    tft().drawRoundRect(r.x, r.y, r.w, r.h, 6, outline);
    centreTextInRect(r.x, r.y + 13, r.w, 16, HOME_TILES[index].key, outline, 2);
    centreTextInRect(r.x, r.y + 39, r.w, 12, HOME_TILES[index].label, text, 1);

    if (dot != IndicatorLevel::None) {
        tft().fillCircle(r.x + r.w - 10, r.y + 10, 3, indicatorColour(dot));
    }
}
}

void drawHomePage(const PageContext& context) {
    const uint8_t selection = context.homeSelection < HOME_TILE_COUNT ? context.homeSelection : 0;

    for (uint8_t i = 0; i < HOME_TILE_COUNT; ++i) {
        drawTile(i, i == selection, dotForPage(HOME_TILES[i].page, context.indicators));
    }

    fieldText(8, 198, 220, 13, "Tap tile | U/I | Enter", Colour::GREY, 1);
}
