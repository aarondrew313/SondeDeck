#pragma once

#include <Arduino.h>

#include "../models/app_status.h"
#include "../models/navigation_info.h"
#include "../models/sonde_telemetry.h"

// The /api/status payload read by the dashboard page.
String buildStatusJson(const SondeState& sonde, const NavigationInfo& navigation, const AppStatus& status);
