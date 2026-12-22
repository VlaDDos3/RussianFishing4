#include "SehWriteU64.h"

namespace RF4::Il2Cpp {
    bool SehWriteU64(uintptr_t addr, uintptr_t value, uintptr_t expectedPre,
        uintptr_t& outPreRead, unsigned long& outExceptionCode,
        unsigned long& outWinError, bool& outPreMismatch) {

        outPreRead = 0;
        outExceptionCode = 0;
        outWinError = 0;
        outPreMismatch = false;

        __try {
            uintptr_t pre = *reinterpret_cast<const uintptr_t*>(addr);
            outPreRead = pre;

            if (pre != expectedPre) {
                outPreMismatch = true;
                return false;
            }

            DWORD oldProtect = 0;
            if (VirtualProtect(reinterpret_cast<void*>(addr), sizeof(uintptr_t),
                PAGE_READWRITE, &oldProtect) == 0) {
                outWinError = GetLastError();
                return false;
            }

            *reinterpret_cast<uintptr_t*>(addr) = value;

            DWORD dummy = 0;
            VirtualProtect(reinterpret_cast<void*>(addr), sizeof(uintptr_t), oldProtect, &dummy);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            outExceptionCode = GetExceptionCode();
            return false;
        }
    }
}