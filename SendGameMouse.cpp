#include "SendGameMouse.h"
#include "GameInputHook.h"
#include <Windows.h>

namespace RF4::Cheats {

    static const ULONG_PTR SYNTHETIC_TAG = 0x52463443;  // "RF4C"

    void SendGameMouseMove(HWND gameHwnd, int x, int y) {
        INPUT inp = {};
        inp.type = INPUT_MOUSE;
        inp.mi.dx = x;
        inp.mi.dy = y;
        inp.mi.mouseData = 0;
        inp.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
        inp.mi.time = 0;
        inp.mi.dwExtraInfo = SYNTHETIC_TAG;

        RECT rc = {};
        GetWindowRect(GetDesktopWindow(), &rc);
        inp.mi.dx = (x * 65535) / (rc.right - rc.left);
        inp.mi.dy = (y * 65535) / (rc.bottom - rc.top);

        SendInput(1, &inp, sizeof(INPUT));
    }

    void SendGameMouseDown(HWND gameHwnd, int x, int y) {
        SendGameMouseMove(gameHwnd, x, y);
        Sleep(5);

        INPUT inp = {};
        inp.type = INPUT_MOUSE;
        inp.mi.dx = 0;
        inp.mi.dy = 0;
        inp.mi.mouseData = 0;
        inp.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
        inp.mi.time = 0;
        inp.mi.dwExtraInfo = SYNTHETIC_TAG;
        SendInput(1, &inp, sizeof(INPUT));
    }

    void SendGameMouseUp(HWND gameHwnd, int x, int y) {
        INPUT inp = {};
        inp.type = INPUT_MOUSE;
        inp.mi.dx = 0;
        inp.mi.dy = 0;
        inp.mi.mouseData = 0;
        inp.mi.dwFlags = MOUSEEVENTF_LEFTUP;
        inp.mi.time = 0;
        inp.mi.dwExtraInfo = SYNTHETIC_TAG;
        SendInput(1, &inp, sizeof(INPUT));
    }
}