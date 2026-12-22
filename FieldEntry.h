#pragma once
#include <Windows.h>
#include <cstdint>
#include <string>

namespace RF4::Il2Cpp {
    struct FieldEntry {
        std::string name;
        int32_t offset;
        bool isStatic;
        uintptr_t fieldInfo;
    };
}