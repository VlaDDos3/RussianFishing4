#include "DumpObjectFieldValues.h"
#include "SehReadU64At.h"
#include "GetObjectName.h"
#include "ReadIl2CppString.h"
#include "Logger.h"
#include "ToHex.h"
#include <cstring>
#include <string>

namespace RF4::Il2Cpp {
    void DumpObjectFieldValues(uintptr_t obj, const char* tag, uintptr_t startOff, uintptr_t endOff) {
        if (obj == 0) return;

        for (uintptr_t off = startOff; off <= endOff; off += 4) {
            uintptr_t w = 0;
            if (!SehReadU64At(obj + off, w)) continue;

            unsigned int low = static_cast<unsigned int>(w & 0xFFFFFFFF);
            int i32 = static_cast<int>(low);
            float f32 = 0.0f;
            std::memcpy(&f32, &low, 4);
            double f64 = 0.0;
            std::memcpy(&f64, &w, 8);

            std::string line = std::string("[catch] ") + tag + " @0x" + Utils::ToHex(off) +
                " i32=" + std::to_string(i32) +
                " f32=" + std::to_string(f32) +
                " f64=" + std::to_string(f64);

            bool ptrLike = (w > 0x10000) && (w < 0x00007FFFFFFFFFFF) && ((w & 0x3) == 0) && (w != obj);
            if (ptrLike) {
                std::string tname = GetObjectName(w);
                if (tname != "<unknown>" && tname != "<badname>") {
                    line += " type=" + tname;

                    // IL2CPP имя класса строки - "String", а не "System.String"
                    if (tname == "String" || tname == "System.String") {
                        std::string s;
                        if (ReadIl2CppString(w, s)) {
                            line += " str=\"" + s + "\"";
                        }
                    }
                }
            }

            Logger::Log(line);
        }
    }
}