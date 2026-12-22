#include "SehReadFloatAt.h"

namespace RF4::Il2Cpp {
    bool SehReadFloatAt(uintptr_t addr, float& outValue) {
        outValue = 0.0f;

        __try {
            outValue = *reinterpret_cast<const float*>(addr);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }
}