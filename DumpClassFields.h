#pragma once
#include <string>

namespace RF4::Il2Cpp {
    // Пишет в лог все поля класса: имя, static-флаг, смещение
    void DumpClassFields(const std::string& namespaze, const std::string& className);
}