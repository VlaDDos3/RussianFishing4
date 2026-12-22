#pragma once
#include <Windows.h>

namespace RF4::Core {
    // Главная функция потока чита
    DWORD WINAPI CheatThreadProc(LPVOID lpParam);
}