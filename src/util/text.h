#pragma once

#include <stddef.h>
#include <string.h>

// Bounded string copy that always terminates. A null source copies as "".
inline void copyText(char* destination, size_t capacity, const char* source) {
    if (capacity == 0) {
        return;
    }

    strncpy(destination, source != nullptr ? source : "", capacity - 1);
    destination[capacity - 1] = '\0';
}

template <size_t N>
inline void copyText(char (&destination)[N], const char* source) {
    copyText(destination, N, source);
}
