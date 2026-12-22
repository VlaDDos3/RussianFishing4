#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // SEH-стерильная запись 8 байт: pre-read fuse -> VirtualProtect -> write -> restore.
    bool SehWriteU64(uintptr_t addr, uintptr_t value, uintptr_t expectedPre,
        uintptr_t& outPreRead, unsigned long& outExceptionCode,
        unsigned long& outWinError, bool& outPreMismatch);
}