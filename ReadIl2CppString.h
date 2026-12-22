#pragma once
#include <Windows.h>
#include <string>

namespace RF4::Il2Cpp {
    // Читает managed-строку System.String (len @+0x10, wchar @+0x14) в UTF-8
    bool ReadIl2CppString(uintptr_t strObj, std::string& out);
}