#pragma once
#include <Windows.h>
#include <string>

namespace RF4::Il2Cpp {
    // Имя класса managed-объекта ("<unknown>" при неудаче)
    std::string GetObjectName(uintptr_t obj);
}