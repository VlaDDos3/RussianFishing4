#include "Logger.h"
#include <fstream>
#include <mutex>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <Windows.h>
#include <sstream>
#include <iomanip>

namespace RF4::Logger {
    static std::ofstream s_logFile;
    static std::mutex s_logMutex;
    static bool s_initialized = false;

    // Фиксированный путь к рабочей директории чита
    static const std::wstring WORK_DIR_W = L"C:\\Users\\User\\Desktop\\cheatrf4";

    // Вспомогательная функция для конвертации wstring в string
    std::string WStringToString(const std::wstring& wstr) {
        if (wstr.empty()) return std::string();
        int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
        std::string strTo(size_needed, 0);
        WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
        return strTo;
    }

    void Initialize(const std::wstring& logFileName) {
        std::lock_guard<std::mutex> lock(s_logMutex);
        if (s_initialized) return;

        try {
            std::filesystem::path workPath(WORK_DIR_W);

            if (!std::filesystem::exists(workPath)) {
                std::filesystem::create_directories(workPath);
            }

            auto fullPath = workPath / logFileName;
            std::string narrowPath = WStringToString(fullPath.wstring());

            s_logFile.open(narrowPath, std::ios::out | std::ios::trunc);

            if (s_logFile.is_open()) {
                s_initialized = true;
                Log("=== RF4 Cheater Logger Initialized ===");
                Log("Work directory: " + WStringToString(WORK_DIR_W));
                Log("Log file: " + narrowPath);
            }
            else {
                OutputDebugStringA("RF4Cheater: Failed to open log file!");
            }
        }
        catch (const std::exception& e) {
            std::string errMsg = "RF4Cheater Logger Init Exception: " + std::string(e.what());
            OutputDebugStringA(errMsg.c_str());
        }
    }

    void Log(const std::string& message) {
        std::lock_guard<std::mutex> lock(s_logMutex);
        if (!s_initialized || !s_logFile.is_open()) return;

        // Получаем текущее время
        auto now = std::chrono::system_clock::now();
        auto time_t_now = std::chrono::system_clock::to_time_t(now);

        // ИСПРАВЛЕНИЕ: Используем struct tm вместо char[] для localtime_s
        struct tm timeInfo;

        // В MSVC localtime_s принимает (tm*, const time_t*)
        // Возвращает errno_t, но мы его игнорируем для логов
        localtime_s(&timeInfo, &time_t_now);

        // Форматируем время в строку вручную через stringstream
        std::ostringstream timeStream;
        timeStream << std::put_time(&timeInfo, "%Y-%m-%d %H:%M:%S");

        // Пишем в файл
        s_logFile << "[" << timeStream.str() << "] " << message << std::endl;

        // Критически важно! Flush буфера
        s_logFile.flush();
    }

    void Shutdown() {
        std::lock_guard<std::mutex> lock(s_logMutex);
        if (s_initialized) {
            Log("=== RF4 Cheater Logger Shutdown ===");
            s_logFile.close();
            s_initialized = false;
        }
    }
}