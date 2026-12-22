#include "SendGameCast.h"
#include <Windows.h>

namespace RF4::Cheats {
    static const ULONG_PTR SYNTH_TAG = 0x52463443; // "RF4C"

    void SendGameCastDown() {
        INPUT in[2] = {};
        in[0].type = INPUT_KEYBOARD;
        in[0].ki.wVk = VK_SHIFT;
        in[1].type = INPUT_MOUSE;
        in[1].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
        in[1].mi.dwExtraInfo = SYNTH_TAG;
        SendInput(2, in, sizeof(INPUT));
    }

    void SendGameCastUp() {
        INPUT in[2] = {};
        in[0].type = INPUT_MOUSE;
        in[0].mi.dwFlags = MOUSEEVENTF_LEFTUP;
        in[0].mi.dwExtraInfo = SYNTH_TAG;
        in[1].type = INPUT_KEYBOARD;
        in[1].ki.wVk = VK_SHIFT;
        in[1].ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(2, in, sizeof(INPUT));
    }
}