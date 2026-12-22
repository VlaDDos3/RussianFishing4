#include "RodTable.h"

namespace RF4::Cheats {
    RodInfo g_rods[4] = {};
    int g_rodLimit = 1;

    int RodTableTouch(uintptr_t inst, unsigned long long nowMs) {
        if (inst == 0) return -1;

        for (int i = 0; i < 4; ++i) {
            if (g_rods[i].used && g_rods[i].inst == inst) {
                g_rods[i].lastSeenMs = nowMs;
                return i;
            }
        }

        for (int i = 0; i < 4 && i < g_rodLimit; ++i) {
            if (!g_rods[i].used) {
                RodInfo& r = g_rods[i];
                r = RodInfo();
                r.inst = inst;
                r.used = true;
                r.id = i;
                r.lastSeenMs = nowMs;
                return i;
            }
        }
        return -1; // удочек больше лимита — игнорируем
    }

    bool RodTableAnyInWater() {
        for (int i = 0; i < 4; ++i) {
            if (g_rods[i].used && g_rods[i].inWater) return true;
        }
        return false;
    }

    int RodTableBiting() {
        for (int i = 0; i < 4; ++i) {
            if (g_rods[i].used && g_rods[i].phase == 1) return i;
        }
        return -1;
    }
}