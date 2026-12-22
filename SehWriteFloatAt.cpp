#include "SehWriteFloatAt.h"

namespace RF4::Il2Cpp {
    static bool WriteFloatSeh(uintptr_t addr, float value, float* readback) {
        __try {
            *reinterpret_cast<float*>(addr) = value;
            if (readback != nullptr) {
                *readback = *reinterpret_cast<float*>(addr);
            }
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            if (readback != nullptr) {
                *readback = 0.0f;
            }
            return false;
        }
    }

    bool SehWriteFloatAt(uintptr_t addr, float value, float* readback) {
        if (addr == 0) {
            if (readback != nullptr) *readback = 0.0f;
            return false;
        }
        return WriteFloatSeh(addr, value, readback);
    }
}