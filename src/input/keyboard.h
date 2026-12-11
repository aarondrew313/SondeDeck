#pragma once

#include <Arduino.h>

// The T-Deck keyboard is a separate MCU on I2C that returns one ASCII byte
// per read (0 when no key is down).
class TDeckKeyboard {
public:
    void begin();

    char readKey();

    // Space or Enter, debounced. Used to leave the splash screen.
    bool continuePressed();

    void setBacklightPercent(uint8_t percent);

private:
    void sendCommand(uint8_t command, uint8_t value);

    uint32_t lastContinueMs_ = 0;
};
