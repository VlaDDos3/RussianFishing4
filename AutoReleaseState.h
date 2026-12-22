#pragma once
#include <Windows.h>

namespace RF4::Cheats {
    extern bool g_autoReleaseArmed;      // Del
    extern bool g_autoHookArmed;         // Insert = AUTO-BOT (всё сразу)
    extern bool g_memHookOn;             // End = тумблер memory-подсечки

    extern int g_pendingKey;             // 0 = нет, иначе VK_BACK / VK_SPACE
    extern unsigned long long g_pendingDueMs;

    // паузы после решений и исходов
    extern unsigned long long g_lastDecisionMs;
    extern unsigned long long g_decisionPauseMs;

    // память-подсечка (write 0x1F4)
    extern bool g_memHookPending;
    extern unsigned long long g_memHookDueMs;
    extern unsigned long long g_memHookLastWriteMs;
    extern int g_memHookAttempts;
    extern int g_memHookHits;

    // состояние боя/воды
    extern bool g_mouseHolding;
    extern bool g_mouseUpRequested;
    extern bool g_hookedSeen;
    extern bool g_rigInWater;
    extern unsigned long long g_waterChangeMs;
    extern unsigned long long g_biteDetectMs;
    extern int g_phasePublic;            // 0 wait | 1 bite window | 2 fight
    extern unsigned long long g_rigLastFireMs;
    extern unsigned long long g_windowAgeMs;   // возраст окна поклёвки по часам игры (f148*1000)

    // заброс
    extern int g_castPhase;              // 0 idle | 1 заряд
    extern unsigned long long g_castStartMs;
    extern unsigned long long g_lastCastEndMs;
    extern unsigned long long g_lastCastReleaseMs;
    extern bool g_castWaterConfirmed;

    extern bool g_beepQueued;

    extern int g_sessionReleased;
    extern int g_sessionAutoKept;
    extern int g_sessionHooked;
}