#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Вызывать ТОЛЬКО с главного потока игры (изнутри хука)!
    // outExceptionCode != 0 — SEH поймал аварию внутри вызова позиции.
    bool GetTransformPosition(uintptr_t transform, float& x, float& y, float& z,
        unsigned long& outExceptionCode);
}