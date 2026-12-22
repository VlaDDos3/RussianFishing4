#pragma once
#include <string>

namespace RF4::Utils {
    // Превращает число в hex-строку вида 0x7FF6A1B20000
    std::string ToHex(unsigned long long value);
}