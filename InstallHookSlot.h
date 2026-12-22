#pragma once
#include <Windows.h>
#include "HookState.h"

namespace RF4::Cheats {
    // Находит класс+MethodInfo и ставит swap hook в слот.
    bool InstallHookSlot(HookSlot& slot, const char* ns, const char* cls,
        const char* method, int argCount, uintptr_t newPointer);
}