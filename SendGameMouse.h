#pragma once
#include <Windows.h>

namespace RF4::Cheats {
    void SendGameMouseDown(HWND gameHwnd, int x, int y);
    void SendGameMouseUp(HWND gameHwnd, int x, int y);
    void SendGameMouseMove(HWND gameHwnd, int x, int y);
}