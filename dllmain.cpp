#include <Windows.h>
#include "StartCheatThread.h"
#include "StopCheatThread.h"
#include "Logger.h"

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        // Вся работа уходит в отдельный поток, DllMain остаётся лёгким
        RF4::Core::StartCheatThread();
        break;

    case DLL_PROCESS_DETACH:
        RF4::Core::StopCheatThread();
        RF4::Logger::Log("DLL detaching from RF4 process.");
        RF4::Logger::Shutdown();
        break;
    }
    return TRUE;
}