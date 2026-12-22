#include "SehWriteFloatRaw.h"

namespace RF4::Il2Cpp {
    bool SehWriteFloatRaw(uintptr_t addr, float value, unsigned long& outExceptionCode) {
        outExceptionCode = 0;

        __try {
            *reinterpret_cast<float*>(addr) = value;
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            outExceptionCode = GetExceptionCode();
            return false;
        }
    }
}