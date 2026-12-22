#include "GameInFocus.h"
#include <Windows.h>

namespace RF4::Cheats {
    bool GameInFocus() {
        HWND fg = GetForegroundWindow();
        if (fg == nullptr) return false;

        DWORD pid = 0;
        GetWindowThreadProcessId(fg, &pid);
        return pid == GetCurrentProcessId();
    }
}