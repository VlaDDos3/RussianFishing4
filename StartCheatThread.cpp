#include "StartCheatThread.h"
#include "CheatThreadState.h"
#include "CheatThreadProc.h"

namespace RF4::Core {
    void StartCheatThread() {
        if (g_cheatThread != nullptr) return; // уже запущен
        g_cheatThread = CreateThread(nullptr, 0, CheatThreadProc, nullptr, 0, nullptr);
    }
}