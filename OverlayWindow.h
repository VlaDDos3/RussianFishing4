#pragma once
#include <Windows.h>

namespace RF4::Core {
    bool OverlayCreate();
    void OverlayDestroy();
    void OverlayPump();
    void OverlaySetText(const char* text);
    void OverlayGetRect(int& x, int& y, int& w, int& h);
}