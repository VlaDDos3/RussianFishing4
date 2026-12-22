#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // SEH-стерильное чтение float. false при access violation.
    bool SehReadFloatAt(uintptr_t addr, float& outValue);
}