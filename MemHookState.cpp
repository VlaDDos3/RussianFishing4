#include "MemHookState.h"

namespace RF4::Cheats {
    bool g_memHookArmed = false;
    int g_memAttempts = 0;
    int g_memHits = 0;
    const float MEMHOOK_VALUE = 29.1f;
}