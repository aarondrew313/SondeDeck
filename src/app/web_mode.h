#pragma once

namespace app {
// Web mode hands control to the browser dashboard. The screen shows the
// dashboard address, the radio keeps decoding, and only Space is read from
// the keyboard (to leave).
void enterWebMode();
void exitWebMode();
void processWebModeInput();
void updateWebMode();

// Rebuilds the JSON the dashboard polls, at most once a second unless forced.
void refreshWebSnapshot(bool force);
}
