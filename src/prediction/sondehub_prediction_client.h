#pragma once

#include <Arduino.h>

#include "../models/navigation_info.h"
#include "../models/prediction_info.h"
#include "../models/sonde_telemetry.h"

// Fetches the SondeHub landing prediction for the tracked sonde. Polls once a
// minute after a success and every 30 s after a failure. Read-only: nothing
// is ever uploaded.
class SondeHubPredictionClient {
public:
    void begin();
    void update(const SondeState& sonde, bool wifiConnected, const NavigationInfo& navigation);
    const PredictionInfo& info() const { return info_; }

private:
    void requestPrediction(const char* serial, const NavigationInfo& navigation);
    bool parseResponse(const String& response, const NavigationInfo& navigation);
    void updateTargetNavigation(const NavigationInfo& navigation);
    void setStatus(const char* status);

    PredictionInfo info_;
    bool lastRequestOk_ = false;
    uint32_t lastAttemptMs_ = 0;
};
