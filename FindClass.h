#pragma once
#include <Windows.h>
#include <string>

namespace RF4::Il2Cpp {
    // Ищет класс по namespace и имени внутри Assembly-CSharp
    uintptr_t FindClass(const std::string& namespaze, const std::string& className);
}