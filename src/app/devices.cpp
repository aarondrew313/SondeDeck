#include "devices.h"

#include "app_state.h"

namespace app {
Sx1262Receiver receiver;
FrequencyManager frequencyManager;
SondeDisplay display;
TDeckKeyboard keyboard;
Trackball trackball;
TouchInput touch;
LocalGps localGps;
SdLogger sdLogger;
BacklightSettings backlight;
WifiConnection wifi;
WebDashboard webDashboard;
SondeHubPredictionClient prediction;

AppState state;
}
