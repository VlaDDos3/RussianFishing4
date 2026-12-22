#include "ModuleScanner.h"
#include "Logger.h"
#include "ToHex.h"
#include <Windows.h>
#include <psapi.h>
#include <string>

// Автоматически подключаем библиотеку psapi, чтобы не добавлять её в свойства проекта
#pragma comment(lib, "psapi.lib")

namespace RF4::Modules {
    void ScanAndLogModules() {
        Logger::Log("--- Module scan start ---");

        HANDLE hProcess = GetCurrentProcess();
        HMODULE modules[1024];
        DWORD bytesNeeded = 0;

        if (!K32EnumProcessModules(hProcess, modules, sizeof(modules), &bytesNeeded)) {
            Logger::Log("ScanAndLogModules: K32EnumProcessModules failed, err=" +
                std::to_string(GetLastError()));
            return;
        }

        int count = static_cast<int>(bytesNeeded / sizeof(HMODULE));
        if (count > 1024) count = 1024;

        for (int i = 0; i < count; ++i) {
            char name[MAX_PATH] = { 0 };
            std::string modName =
                (K32GetModuleBaseNameA(hProcess, modules[i], name, MAX_PATH) > 0)
                ? std::string(name)
                : std::string("unknown");

            uintptr_t base = 0;
            unsigned long size = 0;

            MODULEINFO info = {};
            if (K32GetModuleInformation(hProcess, modules[i], &info, sizeof(info))) {
                base = reinterpret_cast<uintptr_t>(info.lpBaseOfDll);
                size = info.SizeOfImage;
            }

            Logger::Log("[mod] " + modName +
                " base=" + Utils::ToHex(base) +
                " size=" + std::to_string(size));
        }

        Logger::Log("--- Module scan end: " + std::to_string(count) + " modules ---");
    }
}