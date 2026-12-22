#pragma once
#include <Windows.h>
#include <string>

namespace RF4::Il2Cpp {
    // Читает значение static поля как 64-битное слово (указатели, long и т.п.)
    bool ReadStaticU64(const std::string& namespaze, const std::string& className,
        const std::string& fieldName, uintptr_t& outValue);
}