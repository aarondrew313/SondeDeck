#pragma once

#include "../models/app_status.h"

namespace app {
// Recomputes range/bearing from the latest local GPS fix and sonde frame.
void refreshNavigation();

// Gathers everything the screen and web dashboard show into one snapshot.
AppStatus buildStatus();

// Redraws the current page at most once a second unless forced.
void refreshDisplay(bool force);
void forceDisplayRefresh();
}
