#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Возвращает methodPointer и все vtable-копии обратно.
    bool RemoveMethodSwapHook(uintptr_t klass, uintptr_t methodInfo,
        uintptr_t expectedCurrent, uintptr_t originalPointer);
}