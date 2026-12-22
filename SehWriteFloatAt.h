#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // SEH-защищённая запись float по адресу; readback обязателен
    bool SehWriteFloatAt(uintptr_t addr, float value, float* readback);
}