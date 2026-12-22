#include "SehReadU64At.h"

namespace RF4::Il2Cpp {
    bool SehReadU64At(uintptr_t addr, uintptr_t& outValue) {
        outValue = 0;

        __try {
            outValue = *reinterpret_cast<const uintptr_t*>(addr);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }
}