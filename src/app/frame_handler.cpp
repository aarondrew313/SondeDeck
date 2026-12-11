#include "frame_handler.h"

#include "../power/battery_monitor.h"
#include "app_state.h"
#include "devices.h"
#include "screen_refresh.h"
#include "serial_report.h"
#include "web_mode.h"

namespace app {
namespace {
void acceptFrame(const Rs41DecodeResult& result) {
    const bool gpsUsable = result.status == Rs41DecodeStatus::Valid;
    const int8_t rssi = result.telemetry.rssiDbm;

    ++state.counters.validFrames;
    if (gpsUsable) {
        ++state.counters.gpsFrames;
    }
    if (rssi > state.counters.peakRssiDbm) {
        state.counters.peakRssiDbm = rssi;
    }

    state.sonde.heard = true;
    state.sonde.gpsUsable = gpsUsable;
    state.sonde.telemetry = result.telemetry;
    state.lastValidFrameMs = millis();
    frequencyManager.noteValidFrame(result.telemetry.serial, rssi, millis());

    refreshNavigation();
    sdLogger.logFrame(state.sonde, state.navigation, BatteryMonitor::read(), millis());
    prediction.update(state.sonde, wifi.connected(), state.navigation);

    printFrameReport();
    printPredictionUpdate();

    if (state.webMode) {
        refreshWebSnapshot(true);
        webDashboard.handleClient();
    } else {
        refreshDisplay(true);
    }
}

void rejectFrame(const Rs41DecodeResult& result) {
    ++state.counters.rejectedFrames;
    frequencyManager.noteFrameRssi(result.telemetry.rssiDbm);
    printDecodeReject(result);

    if (state.webMode) {
        refreshWebSnapshot(false);
        webDashboard.handleClient();
    } else {
        display.showDecodeFailure(rs41StatusText(result.status), result.telemetry.rssiDbm, buildStatus());
    }
}
}

void handleCapturedFrame() {
    const Rs41DecodeResult result =
        decodeRs41Frame(receiver.frameData(), receiver.frameLength(), receiver.frameRssi());

    if (result.frameAccepted()) {
        acceptFrame(result);
    } else {
        rejectFrame(result);
    }
    receiver.releaseFrame();
}

}
