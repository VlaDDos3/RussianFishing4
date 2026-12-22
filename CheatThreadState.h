#pragma once
#include <Windows.h>
#include <atomic>

namespace RF4::Core {
    extern std::atomic<bool> g_cheatRunning;
    extern HANDLE g_cheatThread;
}