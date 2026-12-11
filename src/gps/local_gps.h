#pragma once

#include <Arduino.h>
#include <TinyGPS++.h>

// The handheld's own GNSS receiver (u-blox MIA-M10Q on the T-Deck Plus).
class LocalGps {
public:
    void begin(uint32_t baud = 38400);

    // Feed any waiting NMEA bytes to the parser. Call often.
    void update();

    bool fixValid(uint32_t maxAgeMs = 5000);
    double latitude();
    double longitude();
    double altitudeMetres();
    uint8_t satellites();
    double hdop();
    uint32_t fixAgeMs();

    uint32_t charsProcessed();
    uint32_t passedChecksumCount();
    uint32_t failedChecksumCount();

private:
    HardwareSerial serial_ = HardwareSerial(1);
    TinyGPSPlus gps_;
};
