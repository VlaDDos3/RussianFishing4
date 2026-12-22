#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // SEH-стерильная прямая запись float без предохранителей и VirtualProtect
    // (GC-куча уже writable). Для force-write из хука.
    bool SehWriteFloatRaw(uintptr_t addr, float value, unsigned long& outExceptionCode);
}