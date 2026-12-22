#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Дампит поля (имя + оффсет) класса живого объекта.
    // Вызывать ТОЛЬКО с главного потока игры (из хука).
    void DumpObjectFields(uintptr_t obj, const char* tag, int maxFields);
}