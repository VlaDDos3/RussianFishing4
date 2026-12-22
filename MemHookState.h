#pragma once

namespace RF4::Cheats {
    extern bool g_memHookArmed;   // End: подсечка записью в память
    extern int  g_memAttempts;
    extern int  g_memHits;
    extern const float MEMHOOK_VALUE; // снимок-курк 0x1F4
}