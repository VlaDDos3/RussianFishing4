#include "CursorControl.h"
#include <Windows.h>

namespace RF4::Core {
    static bool s_open = false;
    static int s_shownCount = 0;

    void CursorUpdate(bool menuOpen) {
        if (menuOpen != s_open) {
            s_open = menuOpen;
            if (!s_open) {
                for (int i = 0; i < s_shownCount; ++i) {
                    ShowCursor(FALSE);
                }
                s_shownCount = 0;
                return;
            }
            ClipCursor(nullptr);
        }

        if (s_open) {
            CURSORINFO ci = {};
            ci.cbSize = sizeof(ci);
            bool showing = (GetCursorInfo(&ci) != FALSE) && ((ci.flags & CURSOR_SHOWING) != 0);
            if (!showing) {
                ShowCursor(TRUE);
                ++s_shownCount;
            }
        }
    }
}