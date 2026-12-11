#pragma once

#include "../gps/local_gps.h"
#include "../models/navigation_info.h"
#include "../models/sonde_telemetry.h"

// Range, bearing and elevation from the handheld to the sonde. Pass a
// SondeState with gpsUsable == false to get just the local GPS fields.
NavigationInfo calculateNavigation(LocalGps& localGps, const SondeState& sonde);
