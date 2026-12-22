#include "HandleHotkeys.h"
#include "HandleHotkeys2.h"
#include "HandleHotkeys3.h"
#include "TweakState.h"
#include "ReadStaticFloat.h"
#include "SafeTweakWrite.h"
#include "RestoreTweaks.h"
#include "HookState.h"
#include "HookedOnInvalidate.h"
#include "HookedFishingSetUpdate.h"
#include "HookedFisherFPSUpdate.h"
#include "InstallHookSlot.h"
#include "RemoveHookSlot.h"
#include "FisherFeatureState.h"
#include "BiteProbeState.h"
#include "AutoReleaseState.h"
#include "Il2HooksetState.h"
#include "Il2HooksetScan.h"
#include "MenuState.h"
#include "SendGameKey.h"
#include "SendGameMouse.h"
#include "SendGameCast.h"
#include "GameInFocus.h"
#include "GameInputHook.h"
#include "SehReadFloatAt.h"
#include "SehReadU64At.h"
#include "SehWriteFloatAt.h"
#include "Logger.h"
#include "ToHex.h"
#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <string>

namespace RF4::Cheats {
    extern float g_fightTension;
    extern bool g_missRetrieveRequested;

    static int s_holdX = 0;
    static int s_holdY = 0;
    static unsigned long long s_fightBaseMs = 0;
    static int s_lostStreak = 0;

    static int s_hookState = 0;
    static unsigned long long s_hookT0 = 0;
    static unsigned long long s_pumpReleaseMs = 0;
    static unsigned long long s_state2LeftMs = 0;

    static int s_il2LastCallIdx = -1;
    static unsigned long long s_il2LastCallMs = 0;
    static bool s_calledThisWindow = false;
    static int s_prevPhase = 0;
    static bool s_prevInWater = true;

    static bool s_statsFrozen = false;

    static const int KEYCODE_MOUSE0 = 323;
    static const unsigned long long HOLD_MIN_MS = 3000;

    // ===== НЕГОЛОДАЙКА: пишем во ВСЕ float-поля шкалы (0x10, 0x18, 0x1C) =====
    void FreezePlayerStats() {
        if (!g_statsWidget) return;
        static const uintptr_t statOffs[4] = { 0x80, 0x88, 0x90, 0xA0 };
        for (int i = 0; i < 4; ++i) {
            uintptr_t stat = 0;
            Il2Cpp::SehReadU64At(g_statsWidget + statOffs[i], stat);
            if (stat == 0) continue;
            float rb = 0.0f;
            Il2Cpp::SehWriteFloatAt(stat + 0x10, 1.0f, &rb);  // base value
            Il2Cpp::SehWriteFloatAt(stat + 0x18, 1.0f, &rb);  // max / second live
            Il2Cpp::SehWriteFloatAt(stat + 0x1C, 1.0f, &rb);  // displayed / smoothed (HUD bar)
        }
    }

    void HandleHotkeys() {
        unsigned long long nowMs = GetTickCount64();

        if (g_beepQueued) {
            g_beepQueued = false;
            Beep(880, 120);
        }

        bool botCanAct = g_autoHookArmed && GameInFocus() && !g_menuOpen && g_slots[1].installed;
        bool botCanHook = botCanAct;
        HWND gh = Core::GameInputGetHwnd();
        HandleUnbreakable();
        HandleAutoSell();

        // ===== НЕГОЛОДАЙКА: каждые 5мс =====
        static unsigned long long s_lastFreezeMs = 0;
        bool freezeOn = (s_statsFrozen || g_autoHookArmed);
        if (freezeOn && g_statsWidget != 0) {
            if (nowMs - s_lastFreezeMs >= 5) {
                s_lastFreezeMs = nowMs;
                FreezePlayerStats();
                static int s_freezeLogCounter = 0;
                if ((++s_freezeLogCounter % 1000) == 0) {
                    float v10 = 0.0f, v18 = 0.0f, v1C = 0.0f;
                    uintptr_t st0 = 0;
                    Il2Cpp::SehReadU64At(g_statsWidget + 0x80, st0);
                    if (st0 != 0) {
                        Il2Cpp::SehReadFloatAt(st0 + 0x10, v10);
                        Il2Cpp::SehReadFloatAt(st0 + 0x18, v18);
                        Il2Cpp::SehReadFloatAt(st0 + 0x1C, v1C);
                    }
                    char sbuf[192];
                    sprintf_s(sbuf, sizeof(sbuf),
                        "[stats] freeze: s1[10=%.2f 18=%.2f 1C=%.2f]", v10, v18, v1C);
                    Logger::Log(sbuf);
                }
            }
        }

        // ===== WATCHDOG =====
        static bool s_watchdogWarned = false;
        static bool s_idleWarned = false;
        bool rigAlive = true;
        if (g_slots[1].installed && g_rigLastFireMs != 0 && (nowMs - g_rigLastFireMs > 8000)) {
            if (g_rigInWater) {
                rigAlive = false;
                if (!s_watchdogWarned) {
                    s_watchdogWarned = true;
                    Logger::Log("[rig] WATCHDOG: FishingSet silent >8s WHILE IN WATER - casts PAUSED");
                }
            }
            else {
                if (!s_idleWarned) {
                    s_idleWarned = true;
                    Logger::Log("[rig] FishingSet silent but rig OUT of water - idle OK, casts allowed");
                }
            }
        }
        else {
            s_watchdogWarned = false;
            s_idleWarned = false;
        }

        // ===== 0) СИГНАЛ «бой закончен» =====
        if (g_mouseUpRequested) {
            g_mouseUpRequested = false;
            if (g_mouseHolding) {
                SendGameMouseUp(gh, s_holdX, s_holdY);
                g_mouseHolding = false;
                Logger::Log("[auto] FIGHT-HOLD UP: landing/escape signal from rig hook");
            }
            if (s_hookState == 2) {
                s_hookState = 0;
                s_fightBaseMs = 0;
            }
        }

        if (s_hookState == 2 && g_phasePublic != 2) {
            if (s_state2LeftMs == 0) s_state2LeftMs = nowMs;
            else if (nowMs - s_state2LeftMs > 1500) {
                if (g_mouseHolding) {
                    SendGameMouseUp(gh, s_holdX, s_holdY);
                    g_mouseHolding = false;
                }
                s_hookState = 0;
                s_fightBaseMs = 0;
                s_state2LeftMs = 0;
                Logger::Log("[auto] safety: fight state stuck outside phase2 - reset");
            }
        }
        else {
            s_state2LeftMs = 0;
        }

        // ===== 1) АВТО-ЗАБРОС =====
        if (g_castPhase == 1 && (!g_autoHookArmed || !g_slots[1].installed)) {
            SendGameCastUp();
            g_castPhase = 0;
            g_lastCastEndMs = nowMs;
            g_lastCastReleaseMs = nowMs;
            Logger::Log("[auto] CAST aborted");
        }

        if (g_castPhase == 0 && g_rigInWater) {
            g_castWaterConfirmed = true;
            s_lostStreak = 0;
        }

        if (botCanAct && rigAlive && g_castPhase == 0) {
            bool idleOk = !g_rigInWater && !g_mouseHolding && s_hookState == 0 &&
                (g_pendingKey == 0) && (g_phasePublic == 0);
            bool animOk = (nowMs - g_lastDecisionMs > g_decisionPauseMs);
            bool cycleOk = g_castWaterConfirmed
                ? (nowMs - g_waterChangeMs > 1500)
                : (nowMs - g_lastCastReleaseMs > 12000);
            if (idleOk && animOk && cycleOk) {
                if (!g_castWaterConfirmed && g_lastCastReleaseMs != 0) {
                    ++s_lostStreak;
                    Logger::Log("[auto] CAST LOST: no water confirm - slow retry (12s rule)");
                    if (s_lostStreak >= 2 && !g_rigInWater &&
                        g_rigLastFireMs != 0 && (nowMs - g_rigLastFireMs > 8000)) {
                        Logger::Log("[rig] rod may be stowed: ready it manually ONCE");
                        s_lostStreak = 0;
                    }
                }
                SendGameCastDown();
                g_castPhase = 1;
                g_castStartMs = nowMs;
                Logger::Log("[auto] CAST: SHIFT+LMB down, charging 1000 ms");
            }
        }
        else if (botCanAct && g_castPhase == 1 && (nowMs - g_castStartMs >= 1000)) {
            SendGameCastUp();
            g_castPhase = 0;
            g_lastCastEndMs = nowMs;
            g_lastCastReleaseMs = nowMs;
            g_castWaterConfirmed = false;
            Logger::Log("[auto] CAST released: rig flying to water");
        }

        // ===== 2) IL2 залп =====
        if (g_phasePublic == 1 && s_prevPhase != 1) {
            s_calledThisWindow = false;
        }

        if (g_il2HookArmed && g_phasePublic == 1 && !s_calledThisWindow &&
            g_windowAgeMs >= 400 && g_il2Count > 0) {
            s_calledThisWindow = true;
            Logger::Log("[il2hs] PULSE WINDOW: UIC volley (KeyCode.Mouse0=323)");
            for (int i = 0; i < g_il2Count && i < 5; ++i) {
                if (g_il2Table[i].selfOverride != SELF_CONTROLLER) continue;
                bool ok = false;
                if (g_il2Table[i].paramType == PT_BOOLKEY)
                    ok = Il2InvokeBoolKey(reinterpret_cast<void*>(g_rigInstance), i, true, KEYCODE_MOUSE0);
                else if (g_il2Table[i].paramType == PT_BOOL)
                    ok = Il2InvokeBool(reinterpret_cast<void*>(g_rigInstance), i, true);
                else
                    ok = Il2InvokeNone(reinterpret_cast<void*>(g_rigInstance), i);
                s_il2LastCallIdx = i;
                s_il2LastCallMs = GetTickCount64();
                Logger::Log("[il2hs] IMMEDIATE cand#" + std::to_string(i) + " " +
                    std::string(g_il2Table[i].name) + " ok=" + (ok ? "1" : "0"));
            }
        }

        // ===== 2b) HOOK-HOLD: мгновенная подсечка =====
        if (botCanHook && g_phasePublic == 1 && s_hookState == 0 && !g_mouseHolding) {
            RECT rc = {};
            GetClientRect(gh, &rc);
            s_holdX = (rc.right - rc.left) / 2;
            s_holdY = (rc.bottom - rc.top) / 2;
            SendGameMouseDown(gh, s_holdX, s_holdY);
            g_mouseHolding = true;
            s_hookState = 1;
            s_hookT0 = nowMs;
            Logger::Log("[auto] HOOK-HOLD: LMB DOWN (instant) at pulse age=" +
                std::to_string(static_cast<unsigned long>(g_windowAgeMs)) + "ms");
        }

        if (g_phasePublic == 2 && s_prevPhase != 2) {
            if (g_il2HookArmed && g_il2FoundIdx < 0 && s_il2LastCallIdx >= 0 &&
                s_calledThisWindow && (nowMs - s_il2LastCallMs) < 1500 && !g_mouseHolding) {
                g_il2FoundIdx = s_il2LastCallIdx;
                Logger::Log("[il2hs] WINNER FOUND: cand#" + std::to_string(s_il2LastCallIdx));
                g_beepQueued = true;
            }
        }

        if (s_prevInWater && !g_rigInWater && g_phasePublic != 2) {
            if (s_il2LastCallIdx >= 0 && (nowMs - s_il2LastCallMs) < 2000 &&
                ((g_il2BadMask >> s_il2LastCallIdx) & 1ULL) == 0) {
                g_il2BadMask |= (1ULL << s_il2LastCallIdx);
                Logger::Log("[il2hs] cand#" + std::to_string(s_il2LastCallIdx) + " blacklisted");
            }
        }
        s_prevPhase = g_phasePublic;
        s_prevInWater = g_rigInWater;

        if (s_hookState == 1) {
            unsigned long long heldMs = nowMs - s_hookT0;
            bool release = false;
            std::string reason;
            if (g_phasePublic == 2) {
                s_hookState = 2;
                s_fightBaseMs = nowMs;
                ++g_sessionHooked;
                Logger::Log("[auto] HOOK-HOLD paid off: fight started (hooked=" +
                    std::to_string(g_sessionHooked) + ")");
            }
            else if (heldMs < HOLD_MIN_MS) {
                // continue holding
            }
            else if (g_phasePublic != 1) { release = true; reason = "window closed after full pull"; }
            else if (g_windowAgeMs > 6500) { release = true; reason = "window expired"; }
            if (release) {
                SendGameMouseUp(gh, s_holdX, s_holdY);
                g_mouseHolding = false;
                s_hookState = 0;
                Logger::Log("[auto] HOOK-HOLD UP: " + reason + " (held " +
                    std::to_string(static_cast<unsigned long>(heldMs)) + "ms)");
            }
        }

        // ===== 3) БОЙ с PUMP =====
        if (g_hookedSeen && g_phasePublic == 2 && !g_mouseHolding && botCanHook && s_hookState != 2) {
            g_hookedSeen = false;
            RECT rc = {};
            GetClientRect(gh, &rc);
            s_holdX = (rc.right - rc.left) / 2;
            s_holdY = (rc.bottom - rc.top) / 2;
            SendGameMouseDown(gh, s_holdX, s_holdY);
            g_mouseHolding = true;
            s_hookState = 2;
            s_fightBaseMs = nowMs;
            ++g_sessionHooked;
            Logger::Log("[auto] FIGHT-HOLD: LMB DOWN (hooked=" +
                std::to_string(g_sessionHooked) + ")");
        }
        else if (g_hookedSeen && g_phasePublic != 2) {
            g_hookedSeen = false;
        }

        if (g_mouseHolding && g_phasePublic == 2) {
            if (s_fightBaseMs == 0) s_fightBaseMs = nowMs;
            bool release = false;
            bool isPump = false;
            std::string reason;
            if (!g_autoHookArmed) { release = true; reason = "bot disarmed"; }
            else if (nowMs - s_fightBaseMs > 60000) { release = true; reason = "60s timeout"; }
            else if (!GameInFocus()) { release = true; reason = "focus lost"; }
            else if ((nowMs - s_fightBaseMs > 800) && g_fightTension > 1.10f) {
                release = true; isPump = true; reason = "pump: tension high";
                s_pumpReleaseMs = nowMs;
            }
            if (release) {
                SendGameMouseUp(gh, s_holdX, s_holdY);
                g_mouseHolding = false;
                if (isPump) {
                    Logger::Log("[auto] FIGHT PUMP UP: tension=" + std::to_string(g_fightTension));
                }
                else {
                    s_hookState = 0;
                    Logger::Log("[auto] FIGHT-HOLD UP: " + reason + " (held " +
                        std::to_string(static_cast<unsigned long>(nowMs - s_fightBaseMs)) + " ms)");
                    s_fightBaseMs = 0;
                }
            }
        }
        else if (!g_mouseHolding && s_hookState == 2 && g_phasePublic == 2) {
            if (botCanHook &&
                (g_fightTension < 0.60f ||
                    (s_pumpReleaseMs != 0 && (nowMs - s_pumpReleaseMs > 700)))) {
                SendGameMouseDown(gh, s_holdX, s_holdY);
                g_mouseHolding = true;
                s_pumpReleaseMs = 0;
                Logger::Log("[auto] FIGHT PUMP DOWN: tension=" + std::to_string(g_fightTension));
            }
        }

        // ===== 4) RETRIEVE =====
        if (g_missRetrieveRequested) {
            g_missRetrieveRequested = false;
            if (botCanHook && g_rigInWater && g_castPhase == 0 &&
                s_hookState == 0 && !g_mouseHolding && g_phasePublic == 0) {
                RECT rc = {};
                GetClientRect(gh, &rc);
                s_holdX = (rc.right - rc.left) / 2;
                s_holdY = (rc.bottom - rc.top) / 2;
                SendGameMouseDown(gh, s_holdX, s_holdY);
                g_mouseHolding = true;
                s_hookState = 3;
                s_hookT0 = nowMs;
                Logger::Log("[auto] RETRIEVE: pulling rig back after failed hookset");
            }
        }
        if (s_hookState == 3) {
            bool done = (!g_rigInWater) || (nowMs - s_hookT0 > 2500);
            if (done) {
                SendGameMouseUp(gh, s_holdX, s_holdY);
                g_mouseHolding = false;
                s_hookState = 0;
                g_castWaterConfirmed = true;
                Logger::Log("[auto] RETRIEVE done: rig out, recasting");
            }
        }

        // ===== stray release =====
        if (g_mouseHolding && s_hookState == 0) {
            SendGameMouseUp(gh, s_holdX, s_holdY);
            g_mouseHolding = false;
            Logger::Log("[auto] safety: stray LMB UP released");
        }

        // ===== 5) Решения по рыбе =====
        if (g_pendingKey != 0) {
            if (nowMs >= g_pendingDueMs) {
                if (GameInFocus()) {
                    int key = g_pendingKey;
                    SendGameKey(key);
                    g_lastDecisionMs = nowMs;
                    if (key == VK_BACK) {
                        g_decisionPauseMs = 2500;
                        ++g_sessionReleased;
                        Logger::Log("[auto] Backspace: RELEASED");
                    }
                    else {
                        g_decisionPauseMs = 1500;
                        ++g_sessionAutoKept;
                        Logger::Log("[auto] Space: KEPT");
                    }
                    // Принудительная заморозка статов сразу после Space/Backspace
                    FreezePlayerStats();
                    g_pendingKey = 0;
                }
            }
        }

        // ===== F4: СНАП =====
        bool down4 = (GetAsyncKeyState(VK_F4) & 0x8000) != 0;
        static bool prevDown4 = false;
        bool pressed4 = down4 && !prevDown4; prevDown4 = down4;
        if (pressed4) {
            static int s_snapId = 0;
            ++s_snapId;
            SnapUIDialogs();
            if (!g_slots[1].installed) {
                Logger::Log("[probe] SNAP ignored: hook not installed (F6 first)");
            }
            else if (g_rigInstance == 0) {
                Logger::Log("[probe] SNAP ignored: rig instance not captured");
            }
            else {
                uintptr_t inst = g_rigInstance;
                float f64 = 0.0f, r58 = 0.0f, r74 = 0.0f;
                uintptr_t w60 = 0, w68 = 0;
                Il2Cpp::SehReadFloatAt(inst + 0x64, f64);
                Il2Cpp::SehReadU64At(inst + 0x60, w60);
                Il2Cpp::SehReadU64At(inst + 0x68, w68);

                uintptr_t ptrRig = 0;
                Il2Cpp::SehReadU64At(inst + 0x48, ptrRig);
                if (ptrRig != 0) {
                    Il2Cpp::SehReadFloatAt(ptrRig + 0x58, r58);
                    Il2Cpp::SehReadFloatAt(ptrRig + 0x74, r74);
                }
                uintptr_t tmp = 0;
                bool bRigD0 = false, bRigF0 = false, bRigF1 = false;
                if (ptrRig != 0) {
                    Il2Cpp::SehReadU64At(ptrRig + 0xD0, tmp); bRigD0 = (tmp & 0xFF) != 0;
                    tmp = 0; Il2Cpp::SehReadU64At(ptrRig + 0xF0, tmp); bRigF0 = (tmp & 0xFF) != 0;
                    tmp = 0; Il2Cpp::SehReadU64At(ptrRig + 0xF1, tmp); bRigF1 = (tmp & 0xFF) != 0;
                }

                uintptr_t ptrBobberUIC = 0;
                bool bUIC68 = false, bUIC69 = false;
                int iUIC6C = 0;
                float fUIC70 = 0, fUIC74 = 0;
                if (ptrRig != 0) {
                    Il2Cpp::SehReadU64At(ptrRig + 0x118, ptrBobberUIC);
                    if (ptrBobberUIC != 0) {
                        tmp = 0; Il2Cpp::SehReadU64At(ptrBobberUIC + 0x68, tmp); bUIC68 = (tmp & 0xFF) != 0;
                        tmp = 0; Il2Cpp::SehReadU64At(ptrBobberUIC + 0x69, tmp); bUIC69 = (tmp & 0xFF) != 0;
                        uintptr_t tmpI = 0;
                        Il2Cpp::SehReadU64At(ptrBobberUIC + 0x6C, tmpI);
                        iUIC6C = (int)(tmpI & 0xFFFFFFFF);
                        Il2Cpp::SehReadFloatAt(ptrBobberUIC + 0x70, fUIC70);
                        Il2Cpp::SehReadFloatAt(ptrBobberUIC + 0x74, fUIC74);
                    }
                }

                uintptr_t ptrBobber = 0;
                float bb108 = 0, bb138 = 0, bb148 = 0, bb158 = 0, bb15C = 0;
                float bb160 = 0, bb164 = 0, bb168 = 0, bb16C = 0, bb170 = 0;
                float b178 = 0, b1A8 = 0, b1C8 = 0;
                if (ptrRig != 0) Il2Cpp::SehReadU64At(ptrRig + 0xD8, ptrBobber);
                if (ptrBobber != 0) {
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x108, bb108);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x138, bb138);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x148, bb148);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x158, bb158);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x15C, bb15C);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x160, bb160);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x164, bb164);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x168, bb168);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x16C, bb16C);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x170, bb170);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x178, b178);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x1A8, b1A8);
                    Il2Cpp::SehReadFloatAt(ptrBobber + 0x1C8, b1C8);
                }

                uintptr_t ptrHook = 0, fishOnHook = 0;
                float hF0 = 0, hF4 = 0, h170 = 0;
                bool hB0 = false;
                if (ptrRig != 0) Il2Cpp::SehReadU64At(ptrRig + 0xC8, ptrHook);
                if (ptrHook != 0) {
                    Il2Cpp::SehReadU64At(ptrHook + 0x138, fishOnHook);
                    Il2Cpp::SehReadFloatAt(ptrHook + 0xF0, hF0);
                    Il2Cpp::SehReadFloatAt(ptrHook + 0xF4, hF4);
                    Il2Cpp::SehReadFloatAt(ptrHook + 0x170, h170);
                    tmp = 0;
                    Il2Cpp::SehReadU64At(ptrHook + 0xB0, tmp);
                    hB0 = (tmp & 0xFF) != 0;
                }

                uintptr_t ptrRigConn = 0, ptrSurfConn = 0;
                float rcTens = 0, rcLim = 0;
                float scSnag = 0, scBreak = 0, scSpring = 0, scSmooth = 0, scCfno = 0;
                Il2Cpp::SehReadU64At(inst + 0x90, ptrRigConn);
                if (ptrRigConn != 0) {
                    Il2Cpp::SehReadFloatAt(ptrRigConn + 0x40, rcTens);
                    Il2Cpp::SehReadFloatAt(ptrRigConn + 0x58, rcLim);
                    Il2Cpp::SehReadU64At(ptrRigConn + 0x20, ptrSurfConn);
                }
                if (ptrSurfConn != 0) {
                    Il2Cpp::SehReadFloatAt(ptrSurfConn + 0x2C, scSnag);
                    Il2Cpp::SehReadFloatAt(ptrSurfConn + 0x30, scBreak);
                    Il2Cpp::SehReadFloatAt(ptrSurfConn + 0x34, scSpring);
                    Il2Cpp::SehReadFloatAt(ptrSurfConn + 0x38, scSmooth);
                    Il2Cpp::SehReadFloatAt(ptrSurfConn + 0x3C, scCfno);
                }

                float statCur[4] = { 0, 0, 0, 0 }, statMax[4] = { 0, 0, 0, 0 }, statK[4] = { 0, 0, 0, 0 };
                static const uintptr_t statOffs[4] = { 0x80, 0x88, 0x90, 0xA0 };
                bool statsOk = false;
                if (g_statsWidget != 0) {
                    statsOk = true;
                    for (int i = 0; i < 4; ++i) {
                        uintptr_t s = 0;
                        Il2Cpp::SehReadU64At(g_statsWidget + statOffs[i], s);
                        if (s == 0) { statsOk = false; break; }
                        Il2Cpp::SehReadFloatAt(s + 0x10, statCur[i]);
                        Il2Cpp::SehReadFloatAt(s + 0x18, statMax[i]);
                        Il2Cpp::SehReadFloatAt(s + 0x1C, statK[i]);
                    }
                }

                char buf[2048];
                sprintf_s(buf, sizeof(buf),
                    "[probe] SNAP #%d ph=%d wat=%d f64=%.3f r74=%.3f p68=%d | "
                    "Rig[D0=%d F0=%d F1=%d] BUIC[68=%d 69=%d 6C=%d 70=%.2f 74=%.2f]",
                    s_snapId, g_phasePublic, g_rigInWater ? 1 : 0,
                    f64, r74, (w68 != 0 ? 1 : 0),
                    bRigD0 ? 1 : 0, bRigF0 ? 1 : 0, bRigF1 ? 1 : 0,
                    bUIC68 ? 1 : 0, bUIC69 ? 1 : 0, iUIC6C, fUIC70, fUIC74);
                Logger::Log(std::string(buf));

                sprintf_s(buf, sizeof(buf),
                    "[probe]   BB[108=%.3f 138=%.3f 148=%.3f 158=%.3f 15C=%.3f "
                    "160=%.3f 164=%.3f 168=%.3f 16C=%.3f 170=%.3f] | "
                    "BOB[178=%.3f 1A8=%.3f 1C8=%.3f]",
                    bb108, bb138, bb148, bb158, bb15C, bb160,
                    bb164, bb168, bb16C, bb170, b178, b1A8, b1C8);
                Logger::Log(std::string(buf));

                sprintf_s(buf, sizeof(buf),
                    "[probe]   HOOK[ptr=%llX fish=%llX B0=%d F0=%.3f F4=%.3f 170=%.3f]",
                    static_cast<unsigned long long>(ptrHook),
                    static_cast<unsigned long long>(fishOnHook),
                    hB0 ? 1 : 0, hF0, hF4, h170);
                Logger::Log(std::string(buf));

                sprintf_s(buf, sizeof(buf),
                    "[probe]   RC[tens=%.3f lim=%.3f] SC[ptr=%llX "
                    "snag=%.3f BREAK=%.3f spring=%.3f smooth=%.3f cfno=%.3f]",
                    rcTens, rcLim,
                    static_cast<unsigned long long>(ptrSurfConn),
                    scSnag, scBreak, scSpring, scSmooth, scCfno);
                Logger::Log(std::string(buf));

                if (statsOk) {
                    sprintf_s(buf, sizeof(buf),
                        "[probe]   STATS: s1=%.2f/%.2f/%.2f s2=%.2f/%.2f/%.2f "
                        "s3=%.2f/%.2f/%.2f s4=%.2f/%.2f/%.2f",
                        statCur[0], statMax[0], statK[0], statCur[1], statMax[1], statK[1],
                        statCur[2], statMax[2], statK[2], statCur[3], statMax[3], statK[3]);
                    Logger::Log(std::string(buf));
                }
                else {
                    Logger::Log("[probe]   STATS: widget not captured yet");
                }
            }
        }
        // ===== F2: НЕЛОМАЙКА (удилище + леска) =====
        bool down2 = (GetAsyncKeyState(VK_F2) & 0x8000) != 0;
        static bool prevDown2 = false;
        bool pressed2 = down2 && !prevDown2; prevDown2 = down2;
        if (pressed2) {
            Logger::Log("[unbreak] F2 key detected, toggling...");
            Beep(1000, 80);
            UnbreakableToggle();
        }
        // ===== F5 =====
        bool down5 = (GetAsyncKeyState(VK_F5) & 0x8000) != 0;
        static bool prevDown5 = false;
        bool pressed5 = down5 && !prevDown5; prevDown5 = down5;
        if (pressed5) {
            s_statsFrozen = !s_statsFrozen;
            if (s_statsFrozen) {
                Logger::Log("[stats] F5 ON: manual freeze (bot armed freezes anyway)");
            }
            else {
                Logger::Log("[stats] F5 OFF: manual freeze removed (bot still freezes while armed)");
            }
        }

        // ===== F6 =====
        bool down6 = (GetAsyncKeyState(VK_F6) & 0x8000) != 0;
        static bool prevDown6 = false;
        bool pressed6 = down6 && !prevDown6; prevDown6 = down6;
        if (pressed6) {
            if (!g_slots[0].installed) {
                Logger::Log("[hook] F6: installing multi-hook");
                InstallHookSlot(g_slots[0], "RF4.Client.UI.Explorer", "RUIEquipmentTable",
                    "OnInvalidate", 0, reinterpret_cast<uintptr_t>(&HookedOnInvalidate));
                InstallHookSlot(g_slots[1], "RF4.Client.FishingScene", "FishingSet",
                    "Update", 0, reinterpret_cast<uintptr_t>(&HookedFishingSetUpdate));
                uintptr_t fn = reinterpret_cast<uintptr_t>(&HookedFisherFPSUpdate);
                if (!InstallHookSlot(g_slots[2], "RF4.Client.FishingScene", "FisherFPSNew", "Update", 0, fn)) {
                    if (!InstallHookSlot(g_slots[2], "RF4.Client.FishingScene", "FisherFPSNew", "LateUpdate", 0, fn)) {
                        InstallHookSlot(g_slots[2], "RF4.Client.FishingScene", "FisherFPSNew", "FixedUpdate", 0, fn);
                    }
                }
                Il2StatsHookInstall();
                Logger::Log("[hook] multi-hook done. Insert=BOT(+release+freeze) F5=FREEZE F6=HOOK F11=SPY");
            }
            else {
                Logger::Log("[hook] F6: removing multi-hook");
                g_mouseUpRequested = true;
                if (Il2SpyInstalled()) Il2SpyRemove();
                RemoveHookSlot(g_slots[0]);
                RemoveHookSlot(g_slots[1]);
                RemoveHookSlot(g_slots[2]);
            }
        }

        // ===== F7/F8/F9/F10/F11 =====
        bool down7 = (GetAsyncKeyState(VK_F7) & 0x8000) != 0;
        static bool prevDown7 = false; bool pressed7 = down7 && !prevDown7; prevDown7 = down7;
        if (pressed7) {
            if (!g_slots[2].installed || !g_fisherOriginsSaved) Logger::Log("[feat] F7: not ready");
            else {
                g_speedHackOn = !g_speedHackOn;
                if (!g_speedHackOn) g_restorePending = true;
                Logger::Log(g_speedHackOn ? "[feat] SPEED HACK ON" : "[feat] SPEED HACK OFF");
            }
        }
        bool down8 = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
        static bool prevDown8 = false; bool pressed8 = down8 && !prevDown8; prevDown8 = down8;
        if (pressed8) {
            if (!g_slots[2].installed || !g_fisherOriginsSaved) Logger::Log("[feat] F8: not ready");
            else {
                g_depthHackOn = !g_depthHackOn;
                if (!g_depthHackOn) g_restorePending = true;
                Logger::Log(g_depthHackOn ? "[feat] DEEP WALK ON" : "[feat] DEEP WALK OFF");
            }
        }
        bool down9 = (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
        static bool prevDown9 = false; bool pressed9 = down9 && !prevDown9; prevDown9 = down9;
        if (pressed9) {
            if (!g_speedHackOn) Logger::Log("[feat] F9: turn ON speed first (F7)");
            else {
                g_speedMultIdx = (g_speedMultIdx + 1) % SPEED_MULT_COUNT;
                g_speedMult = SPEED_MULTS[g_speedMultIdx];
                Logger::Log("[feat] speed mult -> x" + std::to_string(g_speedMult));
            }
        }
        bool down10 = (GetAsyncKeyState(VK_F10) & 0x8000) != 0;
        static bool prevDown10 = false; bool pressed10 = down10 && !prevDown10; prevDown10 = down10;
        if (pressed10) {
            g_telemetryOn = !g_telemetryOn;
            Logger::Log(g_telemetryOn ? "[feat] TELEMETRY ON" : "[feat] TELEMETRY OFF");
        }
        bool down11 = (GetAsyncKeyState(VK_F11) & 0x8000) != 0;
        static bool prevDown11 = false; bool pressed11 = down11 && !prevDown11; prevDown11 = down11;
        if (pressed11) {
            g_biteProbeOn = !g_biteProbeOn;
            if (g_biteProbeOn) {
                bool ok = Il2SpyInstall();
                Logger::Log(ok
                    ? "[probe] BITE PROBE ON: spy hooks + dump"
                    : "[probe] BITE PROBE ON: dump only (spy failed)");
            }
            else {
                Il2SpyRemove();
                Logger::Log("[probe] BITE PROBE OFF");
            }
        }

        // ===== End =====
        bool downEnd = (GetAsyncKeyState(VK_END) & 0x8000) != 0;
        static bool prevDownEnd = false; bool pressedEnd = downEnd && !prevDownEnd; prevDownEnd = downEnd;
        if (pressedEnd) {
            g_il2HookArmed = !g_il2HookArmed;
            g_beepQueued = true;
            if (g_il2HookArmed) {
                if (g_il2Count == 0) Il2HooksetScan();
                if (g_il2FoundIdx >= 0) {
                    Logger::Log("[il2hs] END ON: WINNER locked cand#" +
                        std::to_string(g_il2FoundIdx));
                }
                else {
                    Logger::Log("[il2hs] END ON: UIC volley + paw net");
                }
            }
            else {
                Logger::Log("[il2hs] END OFF: pure paw mode");
            }
        }

        // ===== Insert =====
        bool downIns = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;
        static bool prevDownIns = false; bool pressedIns = downIns && !prevDownIns; prevDownIns = downIns;
        if (pressedIns) {
            g_autoHookArmed = !g_autoHookArmed;
            g_autoReleaseArmed = g_autoHookArmed;
            if (!g_autoHookArmed) {
                g_mouseUpRequested = true;
            }
            Logger::Log(g_autoHookArmed
                ? "[feat] AUTO-BOT ARMED (Insert): cast + hookset + pump + retrieve + release + stats-freeze"
                : "[feat] AUTO-BOT DISARMED (Insert): manual fishing");
        }
    }
}