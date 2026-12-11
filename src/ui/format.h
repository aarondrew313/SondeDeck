#pragma once

#include <Arduino.h>

// Display formatting. Non-finite numbers print as "--".
void formatNumber(char* buffer, size_t length, double value, uint8_t decimals, const char* suffix = "");
void formatSignedNumber(char* buffer, size_t length, double value, uint8_t decimals, const char* suffix = "");
void formatDistance(char* buffer, size_t length, double metres);  // "850m" or "1.25km"
void formatFrequency(char* buffer, size_t length, uint32_t frequencyHz);  // "405.700MHz"
