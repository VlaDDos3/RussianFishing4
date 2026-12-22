#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // SEH-стерильно: класс и указатель имени класса для managed-объекта
    bool SehGetObjectClass(uintptr_t obj, uintptr_t& outKlass, uintptr_t& outNamePtr);
}