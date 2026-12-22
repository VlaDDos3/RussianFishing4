#include "DumpCatchBools.h"
#include "SehReadU64At.h"
#include "Logger.h"
#include <string>

namespace RF4::Il2Cpp {
    void DumpCatchBools(uintptr_t nmh, uintptr_t meta) {
        if (nmh != 0) {
            uintptr_t w = 0;
            if (SehReadU64At(nmh + 0x50, w)) {
                std::string line = "[catch] nmh bools:";
                for (int i = 0; i < 8; ++i) {
                    line += " b" + std::to_string(0x50 + i) + "=" +
                        std::to_string(static_cast<int>((w >> (i * 8)) & 0xFF));
                }
                Logger::Log(line);
            }
        }

        if (meta != 0) {
            uintptr_t w0 = 0, w1 = 0;
            if (SehReadU64At(meta + 0x40, w0)) {
                std::string line = "[catch] meta bools:";
                for (int i = 0; i < 8; ++i) {
                    line += " b" + std::to_string(0x40 + i) + "=" +
                        std::to_string(static_cast<int>((w0 >> (i * 8)) & 0xFF));
                }
                Logger::Log(line);
            }
            if (SehReadU64At(meta + 0x48, w1)) {
                std::string line = "[catch] meta bools2:";
                for (int i = 0; i < 8; ++i) {
                    line += " b" + std::to_string(0x48 + i) + "=" +
                        std::to_string(static_cast<int>((w1 >> (i * 8)) & 0xFF));
                }
                Logger::Log(line);
            }
        }
    }
}