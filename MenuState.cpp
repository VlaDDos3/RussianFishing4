#include "MenuState.h"
#include "AutoReleaseState.h"
#include "FisherFeatureState.h"
#include "BiteProbeState.h"
#include "HookState.h"
#include "Il2HooksetState.h"
#include "Il2HooksetScan.h"
#include "Logger.h"
#include <cstdio>
#include <string>

namespace RF4::Cheats {
    bool g_menuOpen = false;
    int g_menuSelected = 0;

    struct Item {
        const char* label;
        void (*act)();
        const char* (*stat)();
    };

    static void aAutoHook() {
        g_autoHookArmed = !g_autoHookArmed;
        if (!g_autoHookArmed) {
            g_memHookPending = false;
            g_mouseUpRequested = true;
        }
        Logger::Log(g_autoHookArmed ? "[menu] AUTO-BOT ARMED" : "[menu] AUTO-BOT disarmed");
    }
    static const char* sAutoHook() { return g_autoHookArmed ? "ARMED" : "off"; }

    static void aMemHook() {
        g_memHookOn = !g_memHookOn;
        if (!g_memHookOn) g_memHookPending = false;
        Logger::Log(g_memHookOn ? "[menu] MEM-HOOK ENABLED" : "[menu] MEM-HOOK disabled");
    }
    static const char* sMemHook() { return g_memHookOn ? "ON" : "off"; }

    static void aAutoRelease() {
        g_autoReleaseArmed = !g_autoReleaseArmed;
        Logger::Log(g_autoReleaseArmed ? "[menu] AUTO-RELEASE ARMED" : "[menu] AUTO-RELEASE disarmed");
    }
    static const char* sAutoRelease() { return g_autoReleaseArmed ? "ARMED" : "off"; }

    static void aIl2Hook() {
        g_il2HookArmed = !g_il2HookArmed;
        if (g_il2HookArmed) {
            if (g_il2Count == 0) Il2HooksetScan();
            if (g_il2FoundIdx >= 0) {
                Logger::Log("[menu] IL2-HOOK ARMED: WINNER locked = cand#" +
                    std::to_string(g_il2FoundIdx) + " " +
                    std::string(g_il2Table[g_il2FoundIdx].name));
            }
            else {
                Logger::Log("[menu] IL2-HOOK ARMED: CALIBRATION mode (no paw in window)");
            }
        }
        else {
            Logger::Log("[menu] IL2-HOOK disarmed: paw hookset back");
        }
    }
    static const char* sIl2Hook() {
        static char b[64];
        if (!g_il2HookArmed) return "off";
        if (g_il2FoundIdx >= 0) {
            sprintf_s(b, sizeof(b), "WINNER #%d", g_il2FoundIdx);
            return b;
        }
        return "CALIBRATING";
    }

    static void aSpeed() {
        if (!g_slots[2].installed || !g_fisherOriginsSaved) {
            Logger::Log("[menu] speed hack not ready: install hook (F6) on water first");
            return;
        }
        g_speedHackOn = !g_speedHackOn;
        if (!g_speedHackOn) g_restorePending = true;
        Logger::Log(g_speedHackOn ? "[menu] SPEED HACK ON" : "[menu] SPEED HACK OFF (restore queued)");
    }
    static const char* sSpeed() {
        static char b[32];
        if (!g_speedHackOn) return "off";
        sprintf_s(b, sizeof(b), "ON x%.1f", g_speedMult);
        return b;
    }

    static void aMult() {
        g_speedMultIdx = (g_speedMultIdx + 1) % SPEED_MULT_COUNT;
        g_speedMult = SPEED_MULTS[g_speedMultIdx];
        Logger::Log("[menu] speed multiplier -> x" + std::to_string(g_speedMult));
    }
    static const char* sMult() {
        static char b[32];
        sprintf_s(b, sizeof(b), "x%.1f", g_speedMult);
        return b;
    }

    static void aDeep() {
        if (!g_slots[2].installed || !g_fisherOriginsSaved) {
            Logger::Log("[menu] deep walk not ready: install hook (F6) on water first");
            return;
        }
        g_depthHackOn = !g_depthHackOn;
        if (!g_depthHackOn) g_restorePending = true;
        Logger::Log(g_depthHackOn ? "[menu] DEEP WALK ON" : "[menu] DEEP WALK OFF (restore queued)");
    }
    static const char* sDeep() { return g_depthHackOn ? "ON" : "off"; }

    static void aTele() {
        g_telemetryOn = !g_telemetryOn;
        Logger::Log(g_telemetryOn ? "[menu] TELEMETRY ON" : "[menu] TELEMETRY OFF");
    }
    static const char* sTele() { return g_telemetryOn ? "ON" : "off"; }

    static void aProbe() {
        g_biteProbeOn = !g_biteProbeOn;
        Logger::Log(g_biteProbeOn ? "[menu] BITE PROBE ON" : "[menu] BITE PROBE OFF");
    }
    static const char* sProbe() { return g_biteProbeOn ? "ON" : "off"; }

    static const Item ITEMS[] = {
        { "AUTO-BOT cast+hook+pull", aAutoHook, sAutoHook },
        { "IL2-HOOK (End) memory hookset", aIl2Hook, sIl2Hook },
        { "MEM-HOOK write 0x1F4", aMemHook, sMemHook },
        { "AUTO-RELEASE grade=1", aAutoRelease, sAutoRelease },
        { "SPEED HACK", aSpeed, sSpeed },
        { "SPEED MULT", aMult, sMult },
        { "DEEP WALK (TODO)", aDeep, sDeep },
        { "TELEMETRY", aTele, sTele },
        { "BITE PROBE (forensics)", aProbe, sProbe },
    };
    static const int ITEM_COUNT = static_cast<int>(sizeof(ITEMS) / sizeof(ITEMS[0]));

    int MenuItemCount() { return ITEM_COUNT; }
    const char* MenuItemLabel(int i) { return ITEMS[i].label; }
    const char* MenuItemStatus(int i) { return ITEMS[i].stat(); }

    void MenuMove(int dir) {
        g_menuSelected += dir;
        if (g_menuSelected < 0) g_menuSelected = ITEM_COUNT - 1;
        if (g_menuSelected >= ITEM_COUNT) g_menuSelected = 0;
    }

    void MenuActivate(int idx) {
        if (idx >= 0) g_menuSelected = idx;
        ITEMS[g_menuSelected].act();
    }

    void MenuToggle() {
        g_menuOpen = !g_menuOpen;
        Logger::Log(g_menuOpen ? "[menu] OPEN (game input swallowed, cursor alive)" : "[menu] closed (cursor hidden again)");
    }

    void MenuHoverAt(int relX, int relY, int winW, int winH) {
        if (relX < 0 || relY < 0 || relX > winW || relY > winH) return;
        if (relY < MENU_TOP) return;

        int idx = (relY - MENU_TOP) / LINE_H;
        if (idx >= 0 && idx < ITEM_COUNT) {
            g_menuSelected = idx;
        }
    }

    bool MenuClickAt(int relX, int relY, int winW, int winH) {
        if (relX < 0 || relY < 0 || relX > winW || relY > winH) return false;
        if (relY < MENU_TOP) return true;

        int idx = (relY - MENU_TOP) / LINE_H;
        if (idx >= 0 && idx < ITEM_COUNT) {
            MenuActivate(idx);
        }
        return true;
    }
}