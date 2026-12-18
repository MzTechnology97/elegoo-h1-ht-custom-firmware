#pragma once

#include <cstring>

namespace h1::cold::uart {

inline constexpr unsigned historyCapacity = 8;
inline constexpr unsigned messageCapacity = 96;

// Re-check the destination bound at dispatch time, not only while accumulating
// bytes: the OTA session may have ended since the last byte was received.
inline bool copyHistoryLine(char (&destination)[messageCapacity + 1], const char* text, unsigned length) {
    if (!length || length > messageCapacity) return false;
    std::memcpy(destination, text, length);
    destination[length] = '\0';
    return true;
}

} // namespace h1::cold::uart
