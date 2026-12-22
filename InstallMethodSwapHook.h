#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Подменяет MethodInfo->methodPointer И все vtable-копии оригинала.
    bool InstallMethodSwapHook(uintptr_t klass, uintptr_t methodInfo,
        uintptr_t newPointer, uintptr_t& outOriginal);
}