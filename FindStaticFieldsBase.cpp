#include "FindStaticFieldsBase.h"
#include "SehReadU64At.h"
#include "SehReadFloatAt.h"
#include "Logger.h"
#include "ToHex.h"
#include <string>

namespace RF4::Il2Cpp {
    bool FindStaticFieldsBase(uintptr_t klass, int32_t fieldOffset,
        float knownValue, uintptr_t& outBase) {

        outBase = 0;

        // Сканируем первые 0x200 байт структуры класса (0x40 qword)
        for (uintptr_t i = 0; i < 0x40; ++i) {
            uintptr_t word = 0;
            if (!SehReadU64At(klass + i * 8, word)) continue;

            // Кандидат должен выглядеть как указатель пользовательского режима
            if (word < 0x10000) continue;
            if (word > 0x00007FFFFFFFFFFF) continue;
            if ((word & 0x3) != 0) continue;   // выровненный указатель
            if (word == klass) continue;        // не сам класс

            float v = 0.0f;
            if (!SehReadFloatAt(word + static_cast<uintptr_t>(static_cast<int64_t>(fieldOffset)), v)) continue;

            if (v == knownValue) {
                outBase = word;
                Logger::Log("[addr] static_fields base found at klass+" +
                    Utils::ToHex(i * 8) + " = " + Utils::ToHex(word));
                return true;
            }
        }

        Logger::Log("[addr] static_fields base NOT found by scan");
        return false;
    }
}