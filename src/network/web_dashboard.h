#pragma once

#include <Arduino.h>
#include <WebServer.h>

#include "../models/app_status.h"
#include "../models/navigation_info.h"
#include "../models/sonde_telemetry.h"

enum class WebCommandType : uint8_t {
    None,
    ToggleLogging,
    ToggleScan,
    PreviousFrequency,
    NextFrequency,
    ToggleFrequencySource,
    SetFrequencyPresetMode,
    SetFrequencyManualMode,
    SetCountry,
    SetManualFrequencyHz,
    CycleScreenBrightness,
    CycleKeyboardBrightness,
    ToggleDimming,
    ToggleTouch,
    ResetCounters,
    SetWifi
};

struct WebCommand {
    WebCommandType type = WebCommandType::None;
    uint32_t value = 0;
    char text[65] = "";
    char text2[65] = "";
};

class WebDashboard {
public:
    bool begin();
    void stop();
    void handleClient();

    bool running() const;
    const char* ipAddress() const;
    const char* statusText() const;

    bool consumeCommand(WebCommand& command);

    void updateSnapshot(
        const SondeTelemetry* telemetry,
        bool hasTelemetry,
        bool sondeGpsUsable,
        const NavigationInfo& navigation,
        const AppStatus& status
    );

private:
    void handleRoot();
    void handleStatus();
    void handleControl();
    void handleNotFound();

    void queueCommand(const WebCommand& command);
    void appendJsonString(String& output, const char* value);
    void appendJsonNumber(String& output, double value, uint8_t decimals = 6);

    WebServer server_{80};
    bool running_ = false;
    bool routesConfigured_ = false;

    char ipAddress_[20] = "--";
    char statusText_[48] = "off";
    String cachedJson_ = "{}";

    bool commandPending_ = false;
    WebCommand pendingCommand_;
};
