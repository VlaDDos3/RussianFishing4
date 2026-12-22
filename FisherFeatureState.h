#pragma once
#include <Windows.h>

namespace RF4::Cheats {
    // Смещения FisherFPSNew из dump.cs
    constexpr uintptr_t OFF_INTOX_CONTROLLER = 0x20;
    constexpr uintptr_t OFF_WALK_SPEED = 0x28;
    constexpr uintptr_t OFF_HIGH_BOOTS = 0x38;
    constexpr uintptr_t OFF_RUN_SPEED = 0x4C;
    constexpr uintptr_t OFF_WADERS = 0x54;
    constexpr uintptr_t OFF_TRANSFORM = 0x78;

    constexpr float DEEP_VALUE = 5.0f;
    constexpr float SPEED_MULTS[4] = { 1.5f, 2.0f, 3.0f, 5.0f };
    constexpr int SPEED_MULT_COUNT = 4;

    extern uintptr_t g_fisherInstance;
    extern bool g_fisherOriginsSaved;
    extern float g_origWalk;
    extern float g_origRun;
    extern float g_origBoots;
    extern float g_origWaders;
    extern bool g_speedHackOn;
    extern bool g_depthHackOn;   // TODO: кандидат на удаление (персонаж не заходит в воду)
    extern bool g_restorePending;
    extern int g_speedMultIdx;
    extern float g_speedMult;
    extern bool g_telemetryOn;
}