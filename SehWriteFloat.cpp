#include "SehWriteFloat.h"

namespace RF4::Il2Cpp {
    bool SehWriteFloat(uintptr_t addr, float value, float expectedPre,
        float& outPreRead, unsigned long& outExceptionCode,
        unsigned long& outWinError, bool& outPreMismatch) {

        outPreRead = -1.0f;
        outExceptionCode = 0;
        outWinError = 0;
        outPreMismatch = false;

        __try {
            // FUSE 1: pre-read — память должна держать ожидаемое старое значение
            float pre = *reinterpret_cast<const float*>(addr);
            outPreRead = pre;

            if (pre != expectedPre) {
                outPreMismatch = true;
                return false;
            }

            // Снимаем read-only защиту страницы
            DWORD oldProtect = 0;
            if (VirtualProtect(reinterpret_cast<void*>(addr), sizeof(float),
                PAGE_READWRITE, &oldProtect) == 0) {
                outWinError = GetLastError();
                return false;
            }

            // Пишем
            *reinterpret_cast<float*>(addr) = value;

            // Возвращаем исходную защиту
            DWORD dummy = 0;
            VirtualProtect(reinterpret_cast<void*>(addr), sizeof(float), oldProtect, &dummy);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            outExceptionCode = GetExceptionCode();
            return false;
        }
    }
}