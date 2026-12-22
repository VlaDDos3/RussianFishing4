#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Заменяет в регионе класса (Il2CppClass + vtable) все qword, равные oldPointer,
    // на newPointer. Возвращает количество заменённых копий.
    int PatchVtableCopies(uintptr_t klass, uintptr_t oldPointer, uintptr_t newPointer);
}