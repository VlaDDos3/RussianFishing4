#include "ReadIl2CppString.h"
#include "SehReadU64At.h"

namespace RF4::Il2Cpp {
    bool ReadIl2CppString(uintptr_t strObj, std::string& out) {
        out.clear();
        if (strObj == 0) return false;

        uintptr_t lenWord = 0;
        if (!SehReadU64At(strObj + 0x10, lenWord)) return false;

        unsigned int len = static_cast<unsigned int>(lenWord & 0xFFFFFFFF);
        if (len == 0 || len > 256) return false;

        for (unsigned int i = 0; i < len; ++i) {
            uintptr_t charAddr = strObj + 0x14 + static_cast<uintptr_t>(i) * 2;
            uintptr_t aligned = charAddr & ~static_cast<uintptr_t>(7);
            uintptr_t qw = 0;
            if (!SehReadU64At(aligned, qw)) return false;

            unsigned int shift = static_cast<unsigned int>((charAddr & 7) * 8);
            unsigned int cp = static_cast<unsigned int>((qw >> shift) & 0xFFFF);

            // UTF-8 encode (BMP)
            if (cp < 0x80) {
                out += static_cast<char>(cp);
            }
            else if (cp < 0x800) {
                out += static_cast<char>(0xC0 | (cp >> 6));
                out += static_cast<char>(0x80 | (cp & 0x3F));
            }
            else {
                out += static_cast<char>(0xE0 | (cp >> 12));
                out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (cp & 0x3F));
            }
        }
        return true;
    }
}