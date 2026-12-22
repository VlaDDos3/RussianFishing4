#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Форензика улова: сырые значения полей объекта в [startOff..endOff] шаг 4:
    // int32, float, double, тип указателя, строка если System.String.
    void DumpObjectFieldValues(uintptr_t obj, const char* tag, uintptr_t startOff, uintptr_t endOff);
}