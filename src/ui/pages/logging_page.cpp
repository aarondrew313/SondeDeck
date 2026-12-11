#include "pages.h"

#include "../draw.h"

using namespace Draw;

void drawLoggingPage(const PageContext& context) {
    const LoggerStatus& log = context.status.logger;
    char buffer[96];

    snprintf(buffer, sizeof(buffer), "SD: %s", log.available ? "available" : "not found");
    line(38, buffer, log.available ? Colour::GREEN : Colour::AMBER, 2);

    snprintf(buffer, sizeof(buffer), "Logging: %s", log.enabled ? "ON" : "OFF");
    line(70, buffer, log.enabled ? Colour::GREEN : Colour::AMBER);

    snprintf(buffer, sizeof(buffer), "Frames this boot: %lu", static_cast<unsigned long>(log.framesLogged));
    line(88, buffer);

    snprintf(buffer, sizeof(buffer), "Sonde: %s", log.activeSerial[0] ? log.activeSerial : "--");
    line(106, buffer);

    snprintf(buffer, sizeof(buffer), "Track: %s", log.activePath[0] ? log.activePath : "--");
    line(124, buffer);

    line(146, "History root: /logs/sondes", Colour::GREY);
    line(164, "L toggles logging", Colour::GREY);

    snprintf(buffer, sizeof(buffer), "Last write: %s", log.lastWriteOk ? "OK" : "idle/failed");
    line(182, buffer, log.lastWriteOk ? Colour::GREEN : Colour::AMBER);

    if (log.lastError[0] != '\0') {
        snprintf(buffer, sizeof(buffer), "Error: %s", log.lastError);
        line(200, buffer, Colour::AMBER);
    } else {
        blankLine(200);
    }
}
