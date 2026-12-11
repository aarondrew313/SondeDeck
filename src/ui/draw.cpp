#include "draw.h"

#include <string.h>

namespace {
TFT_eSPI display;
bool redrawAll = true;
uint32_t generation = 0;

struct CachedText {
    bool used = false;
    int16_t x = 0;
    int16_t y = 0;
    int16_t width = 0;
    int16_t height = 0;
    uint8_t size = 1;
    uint16_t colour = 0;
    char text[96] = {};
};

constexpr uint8_t TEXT_CACHE_SIZE = 96;
CachedText textCache[TEXT_CACHE_SIZE];

// Records the text for a field and reports whether it is already on screen.
bool alreadyDrawn(int16_t x, int16_t y, int16_t width, int16_t height, const char* text,
                  uint16_t colour, uint8_t size) {
    CachedText* freeEntry = nullptr;
    CachedText* entry = nullptr;

    for (CachedText& candidate : textCache) {
        if (!candidate.used) {
            if (freeEntry == nullptr) {
                freeEntry = &candidate;
            }
        } else if (candidate.x == x && candidate.y == y && candidate.width == width &&
                   candidate.height == height && candidate.size == size) {
            entry = &candidate;
            break;
        }
    }

    bool unchanged = false;
    if (entry != nullptr) {
        unchanged = !redrawAll && entry->colour == colour &&
                    strncmp(entry->text, text, sizeof(entry->text)) == 0;
    } else {
        // When the cache is full, recycle the first slot.
        entry = freeEntry != nullptr ? freeEntry : &textCache[0];
        entry->used = true;
        entry->x = x;
        entry->y = y;
        entry->width = width;
        entry->height = height;
        entry->size = size;
    }

    entry->colour = colour;
    strncpy(entry->text, text, sizeof(entry->text) - 1);
    entry->text[sizeof(entry->text) - 1] = '\0';
    return unchanged;
}

void setTextStyle(uint8_t size) {
    display.setTextDatum(TL_DATUM);
    display.setTextFont(1);
    display.setTextSize(size);
    display.setTextPadding(0);
    display.setTextWrap(false, false);
}

void drawAligned(uint8_t datum, int16_t x, int16_t y, const char* text, uint16_t colour, uint8_t size,
                 uint16_t padding = 0) {
    setTextStyle(size);
    if (datum != TL_DATUM) {
        display.setTextDatum(datum);
    }
    display.setTextColor(colour, Colour::BLACK);
    if (padding != 0) {
        display.setTextPadding(padding);
    }
    display.drawString(text, x, y);
    if (padding != 0) {
        display.setTextPadding(0);
    }
    if (datum != TL_DATUM) {
        display.setTextDatum(TL_DATUM);
    }
}

// Parallelogram leaning right by `slant` pixels, used for the logo.
void slantedBar(int16_t x, int16_t y, int16_t width, int16_t height, int16_t slant,
                uint16_t fill, uint16_t outline) {
    const int16_t x1 = x + slant;
    const int16_t x2 = x + slant + width;
    const int16_t x3 = x + width;
    const int16_t x4 = x;
    const int16_t top = y;
    const int16_t bottom = y + height;

    display.fillTriangle(x1, top, x2, top, x3, bottom, fill);
    display.fillTriangle(x1, top, x3, bottom, x4, bottom, fill);

    display.drawLine(x1, top, x2, top, outline);
    display.drawLine(x2, top, x3, bottom, outline);
    display.drawLine(x3, bottom, x4, bottom, outline);
    display.drawLine(x4, bottom, x1, top, outline);
}
}

namespace Draw {

TFT_eSPI& tft() {
    return display;
}

void setFullRedraw(bool fullRedraw) {
    redrawAll = fullRedraw;
}

bool fullRedraw() {
    return redrawAll;
}

uint32_t screenGeneration() {
    return generation;
}

void forgetCachedText() {
    for (CachedText& entry : textCache) {
        entry.used = false;
        entry.text[0] = '\0';
    }
    ++generation;
}

void clearScreen() {
    forgetCachedText();
    display.resetViewport();
    display.fillScreen(Colour::BLACK);
    display.fillRect(0, 0, Screen::WIDTH, Screen::HEIGHT, Colour::BLACK);
    setTextStyle(1);
}

void clearField(int16_t x, int16_t y, int16_t width, int16_t height) {
    display.fillRect(x, y, width, height, Colour::BLACK);
}

void textAt(int16_t x, int16_t y, const char* text, uint16_t colour, uint8_t size) {
    drawAligned(TL_DATUM, x, y, text, colour, size);
}

void centreTextAt(int16_t y, const char* text, uint16_t colour, uint8_t size) {
    drawAligned(TC_DATUM, Screen::WIDTH / 2, y, text, colour, size);
}

void centreTextInRect(int16_t x, int16_t y, int16_t width, int16_t height, const char* text,
                      uint16_t colour, uint8_t size) {
    drawAligned(MC_DATUM, x + width / 2, y + height / 2, text, colour, size);
}

void fieldText(int16_t x, int16_t y, int16_t width, int16_t height, const char* text,
               uint16_t colour, uint8_t size) {
    if (text == nullptr) {
        text = "";
    }
    if (alreadyDrawn(x, y, width, height, text, colour, size)) {
        return;
    }
    clearField(x, y, width, height);
    drawAligned(TL_DATUM, x, y, text, colour, size, width);
}

void centreFieldText(int16_t x, int16_t y, int16_t width, int16_t height, const char* text,
                     uint16_t colour, uint8_t size) {
    if (text == nullptr) {
        text = "";
    }
    if (alreadyDrawn(x, y, width, height, text, colour, size)) {
        return;
    }
    clearField(x, y, width, height);
    drawAligned(MC_DATUM, x + width / 2, y + height / 2, text, colour, size, width);
}

void rightFieldText(int16_t x, int16_t y, int16_t width, int16_t height, const char* text,
                    uint16_t colour, uint8_t size) {
    const int16_t left = x - width;
    if (alreadyDrawn(left, y, width, height, text, colour, size)) {
        return;
    }
    clearField(left, y, width, height);
    drawAligned(TR_DATUM, x, y, text, colour, size);
}

void statusCode(int16_t x, int16_t y, int16_t width, const char* code, uint16_t colour) {
    char padded[5];
    snprintf(padded, sizeof(padded), "%-3.3s", code != nullptr ? code : "");
    fieldText(x, y, width, 13, padded, colour, 1);
}

void line(int16_t y, const char* text, uint16_t colour, uint8_t size, int16_t x, int16_t width) {
    fieldText(x, y, width, static_cast<int16_t>(size * 8 + 6), text, colour, size);
}

void blankLine(int16_t y, uint8_t size, int16_t x, int16_t width) {
    clearField(x, y, width, static_cast<int16_t>(size * 8 + 6));
}

void labelValue(int16_t x, int16_t y, const char* label, const char* value) {
    fieldText(x, y, 32, 13, label, Colour::GREEN, 1);
    fieldText(x + 34, y, 126, 13, value, Colour::WHITE, 1);
}

void logo() {
    slantedBar(117, 34, 28, 58, 14, Colour::GREEN, Colour::GREEN);
    slantedBar(157, 34, 28, 58, 14, Colour::DARK_GREY, Colour::GREY);
}

uint16_t batteryColour(int percent) {
    if (percent < 0) {
        return Colour::GREY;
    }
    if (percent <= 15) {
        return Colour::RED;
    }
    if (percent <= 30) {
        return Colour::AMBER;
    }
    return Colour::GREEN;
}

void batteryIcon(int16_t x, int16_t y, const BatteryState& battery) {
    constexpr int16_t W = 22;
    constexpr int16_t H = 10;
    const uint16_t colour = batteryColour(battery.percent);

    display.drawRect(x, y, W, H, colour);
    display.drawRect(x + W, y + 3, 2, 4, colour);

    if (battery.percent > 0) {
        display.fillRect(x + 2, y + 2, static_cast<int16_t>((W - 4) * battery.percent / 100), H - 4, colour);
    }

    // Lightning bolt when on USB power.
    if (battery.externalPowerLikely) {
        display.drawLine(x + 11, y + 1, x + 8, y + 6, Colour::WHITE);
        display.drawLine(x + 8, y + 6, x + 13, y + 6, Colour::WHITE);
        display.drawLine(x + 13, y + 6, x + 10, y + H - 1, Colour::WHITE);
    }
}

}
