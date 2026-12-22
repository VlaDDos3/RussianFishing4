#include "ToHex.h"
#include <sstream>
#include <iomanip>

namespace RF4::Utils {
    std::string ToHex(unsigned long long value) {
        std::ostringstream ss;
        ss << "0x" << std::hex << std::uppercase << value;
        return ss.str();
    }
}