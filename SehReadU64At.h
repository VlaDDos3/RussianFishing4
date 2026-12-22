#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // SEH-стерильное чтение 8 байт. false + без логов при access violation.
    bool SehReadU64At(uintptr_t addr, uintptr_t& outValue);
}