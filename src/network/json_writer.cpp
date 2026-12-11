#include "json_writer.h"

void JsonWriter::startMember(const char* key) {
    if (!firstMember_) {
        out_ += ',';
    }
    firstMember_ = false;

    if (key != nullptr) {
        appendQuoted(key);
        out_ += ':';
    }
}

void JsonWriter::open(const char* key, char bracket) {
    startMember(key);
    out_ += bracket;
    firstMember_ = true;
}

void JsonWriter::close(char bracket) {
    out_ += bracket;
    firstMember_ = false;
}

void JsonWriter::appendQuoted(const char* text) {
    out_ += '"';
    for (const char* c = text != nullptr ? text : ""; *c != '\0'; ++c) {
        switch (*c) {
            case '"':  out_ += "\\\""; break;
            case '\\': out_ += "\\\\"; break;
            case '\n': out_ += "\\n"; break;
            case '\r': out_ += "\\r"; break;
            case '\t': out_ += "\\t"; break;
            default:
                // Other control characters are dropped.
                if (static_cast<uint8_t>(*c) >= 32) {
                    out_ += *c;
                }
                break;
        }
    }
    out_ += '"';
}

void JsonWriter::add(const char* key, const char* value) {
    startMember(key);
    appendQuoted(value);
}

void JsonWriter::add(const char* key, bool value) {
    startMember(key);
    out_ += value ? "true" : "false";
}

void JsonWriter::add(const char* key, long value) {
    startMember(key);
    out_ += String(value);
}

void JsonWriter::add(const char* key, unsigned long value) {
    startMember(key);
    out_ += String(value);
}

void JsonWriter::addNumber(const char* key, double value, uint8_t decimals) {
    startMember(key);
    if (!isfinite(value)) {
        out_ += "null";
        return;
    }
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%.*f", static_cast<int>(decimals), value);
    out_ += buffer;
}

void JsonWriter::addNull(const char* key) {
    startMember(key);
    out_ += "null";
}
