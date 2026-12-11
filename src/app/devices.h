#pragma once

#include "../gps/local_gps.h"
#include "../input/keyboard.h"
#include "../input/touch.h"
#include "../input/trackball.h"
#include "../network/web_dashboard.h"
#include "../network/wifi_connection.h"
#include "../power/backlight_settings.h"
#include "../prediction/sondehub_prediction_client.h"
#include "../radio/frequency_manager.h"
#include "../radio/sx1262_receiver.h"
#include "../storage/sd_logger.h"
#include "../ui/display.h"

// The hardware and service objects, created once and shared by the app modules.
namespace app {
extern Sx1262Receiver receiver;
extern FrequencyManager frequencyManager;
extern SondeDisplay display;
extern TDeckKeyboard keyboard;
extern Trackball trackball;
extern TouchInput touch;
extern LocalGps localGps;
extern SdLogger sdLogger;
extern BacklightSettings backlight;
extern WifiConnection wifi;
extern WebDashboard webDashboard;
extern SondeHubPredictionClient prediction;
}
