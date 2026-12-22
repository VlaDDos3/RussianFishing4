#pragma once
#include <Windows.h>

namespace RF4::Cheats {
    struct RodInfo {
        uintptr_t inst;
        bool used;
        int id;
        bool inWater;
        bool hadWater;
        int phase;               // 0 wait | 1 bite window | 2 fight
        float prevF148;
        uintptr_t nmh;
        bool nmhDumped;
        unsigned long long fightStartMs;
        unsigned long long biteMs;
        unsigned long long memW2Ms;
        bool memW1;
        bool memW2;
        float spotX;
        float spotZ;
        unsigned long long lastSeenMs;
    };

    extern RodInfo g_rods[4];
    extern int g_rodLimit;       // 1..4, PageDown

    int  RodTableTouch(uintptr_t inst, unsigned long long nowMs); // slot id или -1
    bool RodTableAnyInWater();
    int  RodTableBiting();       // id удочки в окне клёва, иначе -1
}