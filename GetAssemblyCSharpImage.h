#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Возвращает указатель на image Assembly-CSharp (кэшируется)
    uintptr_t GetAssemblyCSharpImage();
}