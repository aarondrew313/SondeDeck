#include "format.h"

void formatNumber(char* buffer, size_t length, double value, uint8_t decimals, const char* suffix) {
    if (!isfinite(value)) {
        snprintf(buffer, length, "--%s", suffix);
        return;
    }
    snprintf(buffer, length, "%.*f%s", static_cast<int>(decimals), value, suffix);
}

void formatSignedNumber(char* buffer, size_t length, double value, uint8_t decimals, const char* suffix) {
    if (!isfinite(value)) {
        snprintf(buffer, length, "--%s", suffix);
        return;
    }
    snprintf(buffer, length, "%+.*f%s", static_cast<int>(decimals), value, suffix);
}

void formatDistance(char* buffer, size_t length, double metres) {
    if (!isfinite(metres)) {
        snprintf(buffer, length, "--");
    } else if (metres < 1000.0) {
        snprintf(buffer, length, "%.0fm", metres);
    } else {
        snprintf(buffer, length, "%.2fkm", metres / 1000.0);
    }
}

void formatFrequency(char* buffer, size_t length, uint32_t frequencyHz) {
    snprintf(buffer, length, "%.3fMHz", frequencyHz / 1000000.0);
}
