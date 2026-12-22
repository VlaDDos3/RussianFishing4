#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Ищет image по имени ассембли (подстрокой), например "UnityEngine.CoreModule"
    uintptr_t FindImageByName(const char* imageName);
}