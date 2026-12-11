#include "pages.h"

#include "../draw.h"

using namespace Draw;

namespace {
void drawWifiEditor(const WifiEditStatus& edit) {
    char buffer[96];

    snprintf(buffer, sizeof(buffer), "Editing %s   Mode: %s", edit.field, edit.mode);
    fieldText(10, 146, 300, 13, buffer, Colour::GREEN);

    snprintf(buffer, sizeof(buffer), "> %s", edit.value);
    fieldText(10, 164, 300, 13, buffer);

    line(184, "Enter/Ball save  Backspace del", Colour::GREY);
    fieldText(10, 198, 300, 13, "Space ABC/123/SYM  Q/P=0", Colour::GREY);
}

void drawPrediction(const PredictionInfo& prediction) {
    char buffer[96];

    line(146, "SondeHub prediction", Colour::GREEN, 2);

    snprintf(buffer, sizeof(buffer), "Status: %s", prediction.status);
    fieldText(10, 176, 300, 13, buffer, prediction.available ? Colour::GREEN : Colour::AMBER);

    if (!prediction.available) {
        line(194, "Read-only predictions. No upload.", Colour::GREY);
        return;
    }

    snprintf(buffer, sizeof(buffer), "%s %.5f, %.5f", prediction.landed ? "Landed:" : "Pred:",
             prediction.latitude, prediction.longitude);
    fieldText(10, 194, 300, 13, buffer);
}
}

void drawOnlinePage(const PageContext& context) {
    const NetworkStatus& net = context.status.network;
    char buffer[96];

    line(36, "Wi-Fi", Colour::GREEN, 2);

    snprintf(buffer, sizeof(buffer), "Status: %s", net.status);
    fieldText(10, 66, 300, 13, buffer, indicatorColour(context.indicators.online.level));

    snprintf(buffer, sizeof(buffer), "SSID: %s", net.ssid[0] ? net.ssid : "--");
    fieldText(10, 84, 300, 13, buffer);

    if (net.connected) {
        snprintf(buffer, sizeof(buffer), "IP: %s   RSSI: %ld", net.ipAddress[0] ? net.ipAddress : "--",
                 static_cast<long>(net.rssiDbm));
    } else {
        snprintf(buffer, sizeof(buffer), "IP: --");
    }
    fieldText(10, 102, 300, 13, buffer, Colour::GREY);

    line(122, "N SSID   C Password", Colour::GREY);

    if (context.status.wifiEdit.active) {
        drawWifiEditor(context.status.wifiEdit);
    } else {
        drawPrediction(context.status.prediction);
    }
}
