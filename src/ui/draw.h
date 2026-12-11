#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

#include "../config/board_pins.h"
#include "../models/battery_state.h"
#include "colours.h"

// Text and shape helpers shared by every screen.
//
// Text drawn through the "field" helpers is cached by position: redrawing the
// same text in the same colour is skipped, so pages can be redrawn every
// second without flicker. A changed value clears its whole field first, so a
// shorter string never leaves old characters behind.
namespace Draw {

TFT_eSPI& tft();

// Set at the start of each page draw. While true the text cache is bypassed
// and static decoration (lines, frames) is drawn.
void setFullRedraw(bool fullRedraw);
bool fullRedraw();

// Blanks the screen and forgets every cached field.
void clearScreen();
void forgetCachedText();

// Bumped by clearScreen()/forgetCachedText(); lets widgets with their own
// caches notice that the screen was wiped.
uint32_t screenGeneration();

void clearField(int16_t x, int16_t y, int16_t width, int16_t height);

// Uncached text.
void textAt(int16_t x, int16_t y, const char* text, uint16_t colour = Colour::WHITE, uint8_t size = 1);
void centreTextAt(int16_t y, const char* text, uint16_t colour = Colour::WHITE, uint8_t size = 1);
void centreTextInRect(int16_t x, int16_t y, int16_t width, int16_t height, const char* text,
                      uint16_t colour = Colour::WHITE, uint8_t size = 1);

// Cached text fields.
void fieldText(int16_t x, int16_t y, int16_t width, int16_t height, const char* text,
               uint16_t colour = Colour::WHITE, uint8_t size = 1);
void centreFieldText(int16_t x, int16_t y, int16_t width, int16_t height, const char* text,
                     uint16_t colour = Colour::WHITE, uint8_t size = 1);
// x is the right-hand edge.
void rightFieldText(int16_t x, int16_t y, int16_t width, int16_t height, const char* text,
                    uint16_t colour = Colour::WHITE, uint8_t size = 1);
// A fixed-width, space-padded status code such as "S+ ".
void statusCode(int16_t x, int16_t y, int16_t width, const char* code, uint16_t colour);

// One line of page text; height follows the text size.
void line(int16_t y, const char* text, uint16_t colour = Colour::WHITE, uint8_t size = 1,
          int16_t x = 10, int16_t width = Screen::WIDTH - 20);
void blankLine(int16_t y, uint8_t size = 1, int16_t x = 10, int16_t width = Screen::WIDTH - 20);

// Green label followed by a white value, used on the Overview page.
void labelValue(int16_t x, int16_t y, const char* label, const char* value);

void logo();
void batteryIcon(int16_t x, int16_t y, const BatteryState& battery);
uint16_t batteryColour(int percent);

}
