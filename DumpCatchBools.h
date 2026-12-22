#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Печатает байты-флаги nmh (0x50..0x57) и meta (0x40..0x4F) для поиска флага зачётности
    void DumpCatchBools(uintptr_t nmh, uintptr_t meta);
}