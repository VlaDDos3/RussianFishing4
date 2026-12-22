#include "SendGameKey.h"
#include <Windows.h>

namespace RF4::Cheats {
    void SendGameKey(int vkey) {
        INPUT in[2] = {};

        in[0].type = INPUT_KEYBOARD;
        in[0].ki.wVk = static_cast<WORD>(vkey);

        in[1].type = INPUT_KEYBOARD;
        in[1].ki.wVk = static_cast<WORD>(vkey);
        in[1].ki.dwFlags = KEYEVENTF_KEYUP;

        SendInput(2, in, sizeof(INPUT));
    }
}