#include "StopCheatThread.h"
#include "CheatThreadState.h"

namespace RF4::Core {
    void StopCheatThread() {
        g_cheatRunning = false;
        if (g_cheatThread != nullptr) {
            // Даём потоку до 3 секунд корректно выйти
            WaitForSingleObject(g_cheatThread, 3000);
            CloseHandle(g_cheatThread);
            g_cheatThread = nullptr;
        }
    }
}