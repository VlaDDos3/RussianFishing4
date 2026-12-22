#pragma once
#include <Windows.h>
#include <string>

namespace RF4::Modules {
    // Возвращает базовый адрес загруженного модуля или 0, если модуль не найден
    uintptr_t GetModuleBase(const std::wstring& moduleName);
}