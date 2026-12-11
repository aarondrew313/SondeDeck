#include "json_scan.h"

#include <ctype.h>

namespace {
// Index of the first non-space character after "key":, or -1.
int valueStart(const String& json, const char* key) {
    const int keyPos = json.indexOf(String("\"") + key + "\"");
    if (keyPos < 0) {
        return -1;
    }

    const int colon = json.indexOf(':', keyPos);
    if (colon < 0) {
        return -1;
    }

    int pos = colon + 1;
    while (pos < static_cast<int>(json.length()) && isspace(static_cast<unsigned char>(json[pos]))) {
        ++pos;
    }
    return pos;
}
}

namespace JsonScan {

String stringValue(const String& json, const char* key) {
    int pos = valueStart(json, key);
    const int length = json.length();
    if (pos < 0 || pos >= length || json[pos] != '"') {
        return String();
    }
    ++pos;

    String value;
    bool escaped = false;
    while (pos < length) {
        const char c = json[pos++];
        if (escaped) {
            value += c;
            escaped = false;
        } else if (c == '\\') {
            escaped = true;
        } else if (c == '"') {
            break;
        } else {
            value += c;
        }
    }
    return value;
}

String rawValue(const String& json, const char* key) {
    const int pos = valueStart(json, key);
    if (pos < 0) {
        return String();
    }

    int end = pos;
    const int length = json.length();
    while (end < length && json[end] != ',' && json[end] != '}' && json[end] != ']') {
        ++end;
    }

    String value = json.substring(pos, end);
    value.trim();
    return value;
}

bool boolValue(const String& json, const char* key, bool fallback) {
    String value = rawValue(json, key);
    value.toLowerCase();

    if (value == "true" || value == "1") {
        return true;
    }
    if (value == "false" || value == "0") {
        return false;
    }
    return fallback;
}

}

String urlEncode(const char* value) {
    static const char HEX_DIGITS[] = "0123456789ABCDEF";
    String encoded;

    for (const char* p = value != nullptr ? value : ""; *p != '\0'; ++p) {
        const unsigned char c = static_cast<unsigned char>(*p);
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            encoded += static_cast<char>(c);
        } else {
            encoded += '%';
            encoded += HEX_DIGITS[c >> 4];
            encoded += HEX_DIGITS[c & 0x0F];
        }
    }
    return encoded;
}
