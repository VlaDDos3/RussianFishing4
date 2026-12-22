#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // SEH-клетка для записи одного float: pre-read проверка -> VirtualProtect ->
    // запись -> возврат защиты. ВНУТРИ НЕТ ЛОГОВ И C++-ОБЪЕКТОВ (правило C2712).
    bool SehWriteFloat(uintptr_t addr, float value, float expectedPre,
        float& outPreRead, unsigned long& outExceptionCode,
        unsigned long& outWinError, bool& outPreMismatch);
}