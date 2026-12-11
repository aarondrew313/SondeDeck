#pragma once

#include <Arduino.h>

// Minimal key lookups for small, trusted JSON replies. Each finds the first
// occurrence of "key" anywhere in the text; there is no nesting awareness.
namespace JsonScan {
String stringValue(const String& json, const char* key);
String rawValue(const String& json, const char* key);
bool boolValue(const String& json, const char* key, bool fallback);
}

String urlEncode(const char* value);
