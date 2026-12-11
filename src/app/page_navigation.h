#pragma once

#include <Arduino.h>

#include "../ui/page.h"

namespace app {
void goToPage(DisplayPage page);
void openHome();
void selectHomeTile(uint8_t index);
void moveHomeSelection(int8_t delta);

// Space cycles Help -> Icons -> About -> back to the previous page.
void advanceHelpCycle();
// The Info button cycles Help -> Icons -> About -> Help without closing.
void cycleInfoPages();
void closeHelp();
}
