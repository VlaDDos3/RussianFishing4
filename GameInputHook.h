#pragma once
#include <Windows.h>

namespace RF4::Core {
    bool InstallGameInputHook();
    void UninstallGameInputHook();
    HWND GameInputGetHwnd();
}