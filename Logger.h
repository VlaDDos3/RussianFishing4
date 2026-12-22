#pragma once
#include <string>

namespace RF4::Logger {
    // Инициализирует логгер (создает файл в заданной директории)
    void Initialize(const std::wstring& logFileName);

    // Записывает сообщение в лог с временной меткой
    void Log(const std::string& message);

    // Освобождает ресурсы логгера
    void Shutdown();
}