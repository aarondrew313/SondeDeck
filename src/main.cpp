// SondeDeck: RS41 radiosonde receiver for the LilyGO T-Deck Plus.
// The application lives in app/; this file only hands over to it.

#include <Arduino.h>

#include "app/app.h"

void setup() {
    app::setup();
}

void loop() {
    app::loop();
}
