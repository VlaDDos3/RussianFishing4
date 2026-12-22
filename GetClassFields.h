#pragma once
#include <Windows.h>
#include <string>
#include <vector>
#include "FieldEntry.h"

namespace RF4::Il2Cpp {
    // Возвращает все поля класса (имя, смещение, static-флаг, указатель FieldInfo)
    std::vector<FieldEntry> GetClassFields(const std::string& namespaze, const std::string& className);
}