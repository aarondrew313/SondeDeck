#pragma once

#include "../models/battery_state.h"

namespace BatteryMonitor {
void begin();

// Reads and smooths the cell voltage. Call at a steady rate.
BatteryState read();
}
