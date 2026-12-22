#pragma once
#include <cstdint>

namespace RF4::Cheats {

    // ===== bite engine / bot state =====
    extern int g_phasePublic;
    extern unsigned long long g_biteDetectMs;
    extern unsigned long long g_windowAgeMs;
    extern bool g_beepQueued;
    extern bool g_mouseUpRequested;
    extern bool g_mouseHolding;
    extern bool g_hookedSeen;
    extern int g_sessionHooked;
    extern int g_sessionReleased;
    extern int g_sessionAutoKept;
    extern int g_pendingKey;
    extern unsigned long long g_pendingDueMs;
    extern unsigned long long g_lastDecisionMs;
    extern unsigned long long g_decisionPauseMs;
    extern uintptr_t g_rigInstance;
    extern unsigned long long g_rigLastFireMs;
    extern bool g_rigInWater;
    extern unsigned long long g_waterChangeMs;

    // ===== виджет шкал персонажа (неголодайка) =====
    extern uintptr_t g_statsWidget;

    // ===== IL2 hookset: калибровочный скан + залп =====
    enum ParamType {
        PT_NONE = 0,
        PT_BOOL = 1,
        PT_BOOLKEY = 2
    };

    const uintptr_t SELF_CONTROLLER = static_cast<uintptr_t>(1);

    struct Il2MethodSlot {
        uintptr_t ptr = 0;
        ParamType paramType = PT_NONE;
        uintptr_t selfOverride = 0;
        char name[64] = { 0 };
    };

    extern Il2MethodSlot g_il2Table[64];
    extern int g_il2Count;
    extern bool g_il2ScanOk;
    extern unsigned long long g_il2BadMask;
    extern int g_il2CalIdx;
    extern int g_il2FoundIdx;
    extern uintptr_t g_il2GaBase;
    extern bool g_il2HookArmed;
    extern uintptr_t g_il2Controller;

    bool Il2InvokeNone(void* self, int idx);
    bool Il2InvokeBool(void* self, int idx, bool b);
    bool Il2InvokeBoolKey(void* self, int idx, bool b, int key);
    void Il2ResolveController(uintptr_t rigInstance);
}