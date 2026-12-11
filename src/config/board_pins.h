#pragma once

#include <Arduino.h>

// LilyGO T-Deck Plus wiring.
namespace BoardPins {
constexpr uint8_t POWER_ENABLE = 10;

// Shared SPI bus: display, SD card and radio.
constexpr uint8_t SPI_SCK  = 40;
constexpr uint8_t SPI_MISO = 38;
constexpr uint8_t SPI_MOSI = 41;

constexpr uint8_t DISPLAY_CS = 12;
constexpr uint8_t DISPLAY_BACKLIGHT = 42;
constexpr uint8_t SD_CS = 39;

constexpr uint8_t RADIO_NSS   = 9;
constexpr uint8_t RADIO_DIO1  = 45;
constexpr uint8_t RADIO_RESET = 17;
constexpr uint8_t RADIO_BUSY  = 13;

constexpr uint8_t BATTERY_ADC = 4;

// Keyboard and touch controller share this I2C bus.
constexpr uint8_t I2C_SDA = 18;
constexpr uint8_t I2C_SCL = 8;
constexpr uint8_t KEYBOARD_ADDR = 0x55;
constexpr uint8_t TOUCH_INT = 16;

// Only the trackball centre press is used; the roll pins are too noisy.
constexpr uint8_t TRACKBALL_PRESS = 0;

// GNSS UART, named from the ESP32 side (RX receives from the GPS module).
constexpr uint8_t GPS_RX = 44;
constexpr uint8_t GPS_TX = 43;
}

// Panel size in the landscape orientation the UI uses.
namespace Screen {
constexpr int16_t WIDTH = 320;
constexpr int16_t HEIGHT = 240;
}
