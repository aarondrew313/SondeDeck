#pragma once

#include <Arduino.h>

// Appends compact JSON to a String. Commas between members are handled
// automatically; nesting is limited to what the status payload needs.
class JsonWriter {
public:
    explicit JsonWriter(String& out) : out_(out) {}

    void beginObject(const char* key = nullptr) { open(key, '{'); }
    void endObject() { close('}'); }
    void beginArray(const char* key = nullptr) { open(key, '['); }
    void endArray() { close(']'); }

    void add(const char* key, const char* value);
    void add(const char* key, bool value);
    void add(const char* key, long value);
    void add(const char* key, unsigned long value);
    void add(const char* key, int value) { add(key, static_cast<long>(value)); }
    void add(const char* key, unsigned value) { add(key, static_cast<unsigned long>(value)); }

    // Non-finite values are written as null.
    void addNumber(const char* key, double value, uint8_t decimals);
    void addNull(const char* key);

    // Array element.
    void addString(const char* value) { add(nullptr, value); }

private:
    void open(const char* key, char bracket);
    void close(char bracket);
    void startMember(const char* key);
    void appendQuoted(const char* text);

    String& out_;
    bool firstMember_ = true;
};
