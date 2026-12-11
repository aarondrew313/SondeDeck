#include "web_dashboard.h"

#include <WiFi.h>
#include <stdlib.h>

#include "../util/text.h"
#include "web_page.h"
#include "web_status_json.h"

namespace {
struct SimpleCommand {
    const char* name;
    WebCommandType type;
};

// Commands that take no arguments.
constexpr SimpleCommand SIMPLE_COMMANDS[] = {
    {"toggle_log", WebCommandType::ToggleLogging},
    {"toggle_scan", WebCommandType::ToggleScan},
    {"prev_freq", WebCommandType::PreviousFrequency},
    {"next_freq", WebCommandType::NextFrequency},
    {"toggle_source", WebCommandType::ToggleFrequencySource},
    {"preset_mode", WebCommandType::UsePresets},
    {"manual_mode", WebCommandType::UseManualFrequency},
    {"cycle_screen", WebCommandType::CycleScreenBrightness},
    {"cycle_keyboard", WebCommandType::CycleKeyboardBrightness},
    {"toggle_dim", WebCommandType::ToggleAutoDim},
    {"toggle_touch", WebCommandType::ToggleTouch},
    {"reset_counters", WebCommandType::ResetCounters},
};
}

bool WebDashboard::begin() {
    if (WiFi.status() != WL_CONNECTED) {
        copyText(statusText_, "waiting for Wi-Fi");
        copyText(ipAddress_, "--");
        return false;
    }

    if (!routesAdded_) {
        server_.on("/", HTTP_GET, [this]() { server_.send_P(200, "text/html", INDEX_HTML); });
        server_.on("/api/status", HTTP_GET, [this]() {
            server_.sendHeader("Cache-Control", "no-store");
            server_.send(200, "application/json", statusJson_);
        });
        server_.on("/api/control", HTTP_GET, [this]() { handleControl(); });
        server_.on("/api/control", HTTP_POST, [this]() { handleControl(); });
        server_.onNotFound([this]() { server_.send(404, "text/plain", "Not found"); });
        routesAdded_ = true;
    }

    server_.begin();
    running_ = true;

    copyText(ipAddress_, WiFi.localIP().toString().c_str());
    snprintf(statusText_, sizeof(statusText_), "http://%s/", ipAddress_);
    return true;
}

void WebDashboard::stop() {
    if (running_) {
        server_.stop();
    }
    running_ = false;
    copyText(statusText_, "off");
}

void WebDashboard::handleClient() {
    if (running_) {
        server_.handleClient();
    }
}

bool WebDashboard::takeCommand(WebCommand& command) {
    if (!commandPending_) {
        return false;
    }
    command = pendingCommand_;
    pendingCommand_ = WebCommand();
    commandPending_ = false;
    return true;
}

void WebDashboard::updateSnapshot(const SondeState& sonde, const NavigationInfo& navigation,
                                  const AppStatus& status) {
    statusJson_ = buildStatusJson(sonde, navigation, status);
}

void WebDashboard::handleControl() {
    const String name = server_.arg("cmd");
    WebCommand command;

    for (const SimpleCommand& simple : SIMPLE_COMMANDS) {
        if (name == simple.name) {
            command.type = simple.type;
            break;
        }
    }

    if (name == "set_country") {
        command.type = WebCommandType::SetCountry;
        copyText(command.text, server_.arg("country").c_str());
    } else if (name == "set_manual_freq") {
        command.type = WebCommandType::SetManualFrequency;
        command.frequencyHz = static_cast<uint32_t>(atof(server_.arg("mhz").c_str()) * 1000000.0 + 0.5);
    } else if (name == "set_wifi") {
        command.type = WebCommandType::SetWifi;
        copyText(command.text, server_.arg("ssid").c_str());
        copyText(command.text2, server_.arg("pass").c_str());
    }

    if (command.type == WebCommandType::None) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"unknown command\"}");
        return;
    }

    pendingCommand_ = command;
    commandPending_ = true;
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "application/json", "{\"ok\":true}");
}
