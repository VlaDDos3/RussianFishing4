#include "CheatThreadState.h"

namespace RF4::Core {
    std::atomic<bool> g_cheatRunning{ false };
    HANDLE g_cheatThread = nullptr;
}