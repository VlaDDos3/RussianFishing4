#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Возвращает адрес структуры MethodInfo метода (или 0)
    uintptr_t FindMethodInfo(const char* namespaze, const char* className,
        const char* methodName, int argCount);
}