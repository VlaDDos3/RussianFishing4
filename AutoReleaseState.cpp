#include "AutoReleaseState.h"

namespace RF4::Cheats {
    bool g_autoReleaseArmed = false;
    bool g_autoHookArmed = false;
    bool g_memHookOn = true;

    int g_pendingKey = 0;
    unsigned long long g_pendingDueMs = 0;

    unsigned long long g_lastDecisionMs = 0;
    unsigned long long g_decisionPauseMs = 3500;

    bool g_memHookPending = false;
    unsigned long long g_memHookDueMs = 0;
    unsigned long long g_memHookLastWriteMs = 0;
    int g_memHookAttempts = 0;
    int g_memHookHits = 0;

    bool g_mouseHolding = false;
    bool g_mouseUpRequested = false;
    bool g_hookedSeen = false;
    bool g_rigInWater = false;
    unsigned long long g_waterChangeMs = 0;
    unsigned long long g_biteDetectMs = 0;
    int g_phasePublic = 0;
    unsigned long long g_rigLastFireMs = 0;
    unsigned long long g_windowAgeMs = 0;

    int g_castPhase = 0;
    unsigned long long g_castStartMs = 0;
    unsigned long long g_lastCastEndMs = 0;
    unsigned long long g_lastCastReleaseMs = 0;
    bool g_castWaterConfirmed = false;

    bool g_beepQueued = false;

    int g_sessionReleased = 0;
    int g_sessionAutoKept = 0;
    int g_sessionHooked = 0;
}