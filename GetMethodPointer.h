#pragma once
#include <Windows.h>
#include <string>

namespace RF4::Il2Cpp {
    // Возвращает реальный адрес нативного кода метода
    uintptr_t GetMethodPointer(const std::string& namespaze, const std::string& className,
        const std::string& methodName, int argCount);
}