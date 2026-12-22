#include "DirectWriteStaticFloat.h"
#include "GetStaticFieldAddress.h"
#include "SehWriteFloat.h"
#include "Logger.h"
#include "ToHex.h"
#include <Windows.h>
#include <string>

namespace RF4::Il2Cpp {
    bool DirectWriteStaticFloat(const char* namespaze, const char* className,
        const char* fieldName, float value, float expectedPre,
        unsigned long& outExceptionCode) {

        outExceptionCode = 0;

        // knownValue = expectedPre: скан калибруется по значению, которое сейчас в памяти
        uintptr_t addr = GetStaticFieldAddress(namespaze, className, fieldName, expectedPre);
        if (addr == 0) {
            Logger::Log("[direct] cannot resolve address for write");
            return false;
        }

        float preRead = -1.0f;
        unsigned long winErr = 0;
        bool preMismatch = false;

        bool ok = SehWriteFloat(addr, value, expectedPre,
            preRead, outExceptionCode, winErr, preMismatch);

        // Логируем ТОЛЬКО здесь, вне SEH-клетки
        if (preMismatch) {
            Logger::Log("[direct] PRE-READ MISMATCH at " + Utils::ToHex(addr) +
                ": memory holds " + std::to_string(preRead) +
                ", expected " + std::to_string(expectedPre) +
                " - write aborted, memory untouched");
            return false;
        }
        if (winErr != 0) {
            Logger::Log("[direct] VirtualProtect failed at " + Utils::ToHex(addr) +
                ", err=" + std::to_string(winErr));
            return false;
        }
        if (outExceptionCode != 0) {
            Logger::Log("[direct] exception at " + Utils::ToHex(addr) +
                ": " + Utils::ToHex(outExceptionCode));
            return false;
        }
        if (ok) {
            Logger::Log("[direct] write OK at " + Utils::ToHex(addr) +
                " pre=" + std::to_string(preRead) +
                " -> new=" + std::to_string(value));
        }
        return ok;
    }
}