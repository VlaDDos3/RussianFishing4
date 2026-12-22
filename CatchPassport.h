#pragma once
#include <Windows.h>
#include <string>

namespace RF4::Cheats {
    // Паспорт улова v2: красный флаг = новый вид ИЛИ грейд вне {1,2}.
    // Печатает строку таблицы вида (grade/weight/f24/f48) для карты кодов.
    bool ProcessCatchPassport(const std::string& speciesCode, int grams, uintptr_t meta, int grade);
}