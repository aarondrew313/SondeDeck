#pragma once

namespace app {
// Pushes the current screen and keyboard brightness to the hardware.
void applyBacklight();
// Records a key press or touch and wakes the screen if it was dimmed.
void noteUserActivity();
// Dims the screen after the inactivity timeout, when auto-dim is on.
void updateAutoDim();
}
