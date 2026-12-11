#pragma once

#include <Arduino.h>
#include <WebServer.h>

#include "../models/app_status.h"
#include "../models/navigation_info.h"
#include "../models/sonde_telemetry.h"
#include "web_command.h"

// HTTP server for the dashboard. Routes:
//   GET  /             the dashboard page
//   GET  /api/status   cached JSON snapshot
//   POST /api/control  ?cmd=... queues one WebCommand
class WebDashboard {
public:
    // Fails (and stays stopped) until Wi-Fi is connected.
    bool begin();
    void stop();
    void handleClient();

    bool running() const { return running_; }
    const char* ipAddress() const { return ipAddress_; }
    const char* statusText() const { return statusText_; }

    bool takeCommand(WebCommand& command);
    void updateSnapshot(const SondeState& sonde, const NavigationInfo& navigation, const AppStatus& status);

private:
    void handleControl();

    WebServer server_{80};
    bool running_ = false;
    bool routesAdded_ = false;

    char ipAddress_[20] = "--";
    char statusText_[48] = "off";
    String statusJson_ = "{}";

    // Only the latest command is kept; the loop drains it every pass.
    bool commandPending_ = false;
    WebCommand pendingCommand_;
};
