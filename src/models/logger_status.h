#pragma once

#include <Arduino.h>

struct LoggerStatus {
    bool available = false;
    bool enabled = false;
    bool lastWriteOk = false;
    uint32_t framesLogged = 0;

    char activeSerial[12] = "";
    char activePath[64] = "";
    char lastError[80] = "";
};
