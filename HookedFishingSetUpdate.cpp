#include "HookedFishingSetUpdate.h"
#include "HookState.h"
#include "BiteProbeState.h"
#include "ProbeOffsets.h"
#include "SehReadFloatAt.h"
#include "SehReadU64At.h"
#include "GetObjectName.h"
#include "ReadIl2CppString.h"
#include "DumpObjectFields.h"
#include "DumpObjectFieldValues.h"
#include "DumpCatchBools.h"
#include "CatchPassport.h"
#include "SpeciesNames.h"
#include "AutoReleaseState.h"
#include "Il2HooksetState.h"
#include "Il2HooksetScan.h"
#include "GameInputHook.h"
#include "GameInFocus.h"
#include "SendGameMouse.h"
#include "Logger.h"
#include "ToHex.h"
#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <string>

namespace RF4::Cheats {

    extern void FreezePlayerStats();

    // === определения глобалов для HandleHotkeys (pump + retrieve) ===
    float g_fightTension = 0.0f;
    bool g_missRetrieveRequested = false;

    static int s_pawX = 0;
    static int s_pawY = 0;
    static bool s_pawHold = false;
    static unsigned long long s_pawT0 = 0;

    static void PawDown() {
        HWND gh = Core::GameInputGetHwnd();
        if (gh == nullptr) return;
        RECT rc = {};
        GetClientRect(gh, &rc);
        s_pawX = (rc.right - rc.left) / 2;
        s_pawY = (rc.bottom - rc.top) / 2;
        SendGameMouseDown(gh, s_pawX, s_pawY);
        s_pawHold = true;
        s_pawT0 = GetTickCount64();
        g_mouseHolding = true;
    }

    static void PawUp(const char* reason) {
        if (!s_pawHold) return;
        SendGameMouseUp(Core::GameInputGetHwnd(), s_pawX, s_pawY);
        s_pawHold = false;
        g_mouseHolding = false;
        Logger::Log(std::string("[auto] PAW-HOOK UP: ") + reason + " (held " +
            std::to_string(static_cast<unsigned long>(GetTickCount64() - s_pawT0)) + "ms)");
    }

    void HookedFishingSetUpdate(void* self) {
        long n = InterlockedIncrement(&g_slots[1].fireCount);
        uintptr_t inst = reinterpret_cast<uintptr_t>(self);

        g_rigLastFireMs = GetTickCount64();

        if (g_rigInstance != inst) {
            g_rigInstance = inst;
            Logger::Log("[rig] instance captured: " + Utils::ToHex(inst));
            if (g_il2Count == 0) Il2HooksetScan();
        }

        float f64 = 0.0f, f148 = 0.0f, f1F4 = 0.0f;
        uintptr_t w60 = 0, w68 = 0, w130 = 0, w200 = 0;
        uintptr_t w50 = 0, w74 = 0, w8C = 0, w8D = 0, w8E = 0;
        Il2Cpp::SehReadFloatAt(inst + 0x64, f64);
        Il2Cpp::SehReadFloatAt(inst + 0x148, f148);
        Il2Cpp::SehReadFloatAt(inst + 0x1F4, f1F4);
        Il2Cpp::SehReadU64At(inst + 0x60, w60);
        Il2Cpp::SehReadU64At(inst + 0x68, w68);
        Il2Cpp::SehReadU64At(inst + 0x130, w130);
        Il2Cpp::SehReadU64At(inst + 0x200, w200);
        Il2Cpp::SehReadU64At(inst + 0x50, w50);
        Il2Cpp::SehReadU64At(inst + 0x74, w74);
        Il2Cpp::SehReadU64At(inst + 0x8C, w8C);
        Il2Cpp::SehReadU64At(inst + 0x8D, w8D);
        Il2Cpp::SehReadU64At(inst + 0x8E, w8E);
        int st200 = static_cast<int>(w200 & 0xFFFFFFFF);
        unsigned flags = static_cast<unsigned>(w50 & 0xFF)
            | (static_cast<unsigned>(w74 & 0xFF) << 4)
            | (static_cast<unsigned>(w8C & 0xFF) << 8)
            | (static_cast<unsigned>(w8D & 0xFF) << 12)
            | (static_cast<unsigned>(w8E & 0xFF) << 16);
        bool inWater = ((w60 & 0xFF) == 1);

        uintptr_t ptrRig = 0;
        float rig58 = 0.0f, rig74 = 0.0f;
        Il2Cpp::SehReadU64At(inst + 0x48, ptrRig);
        if (ptrRig != 0) {
            Il2Cpp::SehReadFloatAt(ptrRig + 0x58, rig58);
            Il2Cpp::SehReadFloatAt(ptrRig + 0x74, rig74);
        }
        g_fightTension = rig74;

        uintptr_t ptrBobberUIC = 0;
        bool bBobberD0 = false, bBobberF0 = false, bBobberF1 = false;
        bool bUIC68 = false, bUIC69 = false;
        int iUIC6C = 0;
        float fUIC70 = 0.0f, fUIC74 = 0.0f;
        if (ptrRig != 0) {
            uintptr_t tmp = 0;
            Il2Cpp::SehReadU64At(ptrRig + 0xD0, tmp); bBobberD0 = (tmp & 0xFF) != 0;
            tmp = 0; Il2Cpp::SehReadU64At(ptrRig + 0xF0, tmp); bBobberF0 = (tmp & 0xFF) != 0;
            tmp = 0; Il2Cpp::SehReadU64At(ptrRig + 0xF1, tmp); bBobberF1 = (tmp & 0xFF) != 0;

            Il2Cpp::SehReadU64At(ptrRig + 0x118, ptrBobberUIC);
            if (ptrBobberUIC != 0) {
                tmp = 0; Il2Cpp::SehReadU64At(ptrBobberUIC + 0x68, tmp); bUIC68 = (tmp & 0xFF) != 0;
                tmp = 0; Il2Cpp::SehReadU64At(ptrBobberUIC + 0x69, tmp); bUIC69 = (tmp & 0xFF) != 0;
                uintptr_t tmpI = 0;
                Il2Cpp::SehReadU64At(ptrBobberUIC + 0x6C, tmpI); iUIC6C = (int)(tmpI & 0xFFFFFFFF);
                Il2Cpp::SehReadFloatAt(ptrBobberUIC + 0x70, fUIC70);
                Il2Cpp::SehReadFloatAt(ptrBobberUIC + 0x74, fUIC74);
            }
        }

        static bool s_inWater = false;
        static float s_prevF64 = 0.0f;
        static float s_prevRig74 = 0.0f;
        static int s_prevW74bit = 0;
        static int s_phase = 0;
        static uintptr_t s_nmh = 0;
        static bool s_nmhDumped = false;
        static int s_sessionCatches = 0;
        static unsigned long long s_fightStartMs = 0;
        static unsigned long long s_deadSince = 0;
        static unsigned long long s_cooldownUntil = 0;
        static unsigned long long s_waterSinceMs = 0;
        static unsigned long long s_lastAliveMs = 0;
        static unsigned s_prevFlags = 0xFFFFFFFF;

        unsigned long long nowT = GetTickCount64();

        g_phasePublic = s_phase;
        if (s_phase != 1) g_windowAgeMs = 0;

        if (inWater != s_inWater) {
            g_rigInWater = inWater;
            g_waterChangeMs = nowT;
        }

        if (inWater && !s_inWater) {
            s_phase = 0;
            s_prevF64 = 0.0f;
            s_prevRig74 = 0.0f;
            s_prevW74bit = 0;
            s_waterSinceMs = nowT;
            s_lastAliveMs = 0;
            s_prevFlags = 0xFFFFFFFF;
            s_deadSince = 0;
            PawUp("rig left water");
            Logger::Log("[bite] rig in water, waiting...");
        }

        if (inWater && s_prevFlags != 0xFFFFFFFF && flags != s_prevFlags) {
            char fb[224];
            sprintf_s(fb, sizeof(fb),
                "[rig] FLAGS 50/74/8C/8D/8E: %05X -> %05X | phase=%d f64=%.2f rig74=%.3f",
                s_prevFlags, flags, s_phase, f64, rig74);
            Logger::Log(fb);
        }
        if (inWater) s_prevFlags = flags;

        if (inWater && (nowT - s_lastAliveMs > 10000)) {
            s_lastAliveMs = nowT;
            char alive[320];
            sprintf_s(alive, sizeof(alive),
                "[rig] alive: inWaterAge=%lus phase=%d f64=%.2f rig74=%.3f flags=%05X | "
                "Bobber[D0=%d F0=%d F1=%d] UIC[68=%d 69=%d 6C=%d 70=%.2f 74=%.2f]",
                static_cast<unsigned long>((nowT - s_waterSinceMs) / 1000), s_phase, f64,
                rig74, flags,
                bBobberD0 ? 1 : 0, bBobberF0 ? 1 : 0, bBobberF1 ? 1 : 0,
                bUIC68 ? 1 : 0, bUIC69 ? 1 : 0, iUIC6C, fUIC70, fUIC74);
            Logger::Log(alive);
        }

        bool tension = (rig74 > 0.05f);

        if (inWater && s_inWater) {
            if (s_phase == 0) {
                bool splashFree = (nowT - s_waterSinceMs > 4500);
                int w74bit = (flags >> 4) & 1;
                if (splashFree && nowT >= s_cooldownUntil &&
                    s_prevW74bit == 0 && w74bit == 1) {
                    s_phase = 1;
                    g_phasePublic = 1;
                    g_biteDetectMs = nowT;
                    g_windowAgeMs = 0;
                    Logger::Log("[bite] FLAG-BITE: w74 memory flag flipped (early window) inWaterAge=" +
                        std::to_string(static_cast<unsigned long>(nowT - s_waterSinceMs)) + "ms");
                    if (g_autoHookArmed) {
                        g_beepQueued = true;
                        g_mouseUpRequested = false;
                    }
                }
                else if (splashFree && nowT >= s_cooldownUntil &&
                    s_prevRig74 <= 0.020f && rig74 > 0.020f) {
                    s_phase = 1;
                    g_phasePublic = 1;
                    g_biteDetectMs = nowT;
                    g_windowAgeMs = 0;
                    Logger::Log("[bite] PULSE: fish touching bait (rig74 " +
                        std::to_string(s_prevRig74) + " -> " + std::to_string(rig74) +
                        ") inWaterAge=" +
                        std::to_string(static_cast<unsigned long>(nowT - s_waterSinceMs)) + "ms");
                    if (g_autoHookArmed) {
                        g_beepQueued = true;
                        g_mouseUpRequested = false;
                    }
                }
                else if (f64 < 0.001f && rig74 > 0.05f) {
                    s_phase = 2;
                    g_phasePublic = 2;
                    s_fightStartMs = nowT;
                    g_hookedSeen = true;
                    Logger::Log("[bite] HOOKED (late tension): fight already running rig74=" +
                        std::to_string(rig74));
                }
                s_prevW74bit = w74bit;
            }
            else if (s_phase == 1) {
                g_windowAgeMs = nowT - g_biteDetectMs;
                if (f64 < 0.001f) {
                    s_phase = 2;
                    g_phasePublic = 2;
                    s_fightStartMs = nowT;
                    g_hookedSeen = true;
                    Logger::Log("[bite] HOOKED: hookset registered (f64->0) at pulse age=" +
                        std::to_string(static_cast<unsigned long>(g_windowAgeMs)) + "ms rig74=" +
                        std::to_string(rig74) + (s_pawHold ? " | paw hold continues" : ""));
                }
                else if (rig74 < 0.01f) {
                    static unsigned long long lowSince = 0;
                    if (lowSince == 0) lowSince = nowT;
                    else if ((nowT - lowSince > 600) && (g_windowAgeMs > 1200)) {
                        Logger::Log("[bite] MISS: pulse ended without hookset (age=" +
                            std::to_string(static_cast<unsigned long>(g_windowAgeMs)) + "ms)");
                        PawUp("pulse ended, no hookset");
                        s_phase = 0;
                        g_phasePublic = 0;
                        s_cooldownUntil = nowT + 400;
                        lowSince = 0;
                        g_missRetrieveRequested = true;
                    }
                }
                if (s_phase == 1 && g_windowAgeMs > 6000) {
                    Logger::Log("[bite] MISS: pulse window timeout 6s");
                    PawUp("pulse timeout");
                    s_phase = 0;
                    g_phasePublic = 0;
                    s_cooldownUntil = nowT + 400;
                    g_missRetrieveRequested = true;
                }
            }
            else if (s_phase == 2) {
                bool fightDead = (w68 == 0) && (rig74 < 0.02f) && (f64 >= 0.5f);
                if (fightDead) {
                    if (s_deadSince == 0) s_deadSince = nowT;
                    else if (nowT - s_deadSince > 1200) {
                        Logger::Log("[bite] ESCAPE: fight ended without landing");
                        if (s_fightStartMs != 0) {
                            Logger::Log("[bite] fight lasted " +
                                std::to_string(static_cast<unsigned long>(nowT - s_fightStartMs)) + " ms");
                            s_fightStartMs = 0;
                        }
                        g_mouseUpRequested = true;
                        PawUp("escape");
                        s_phase = 0;
                        g_phasePublic = 0;
                        s_cooldownUntil = nowT + 1200;
                        s_deadSince = 0;
                    }
                }
                else {
                    s_deadSince = 0;
                }
            }
        }

        if (w68 != 0 && s_nmh == 0) {
            Logger::Log("[bite] CATCH: landing object appeared");

            if (s_fightStartMs != 0) {
                Logger::Log("[bite] LANDED: fight lasted " +
                    std::to_string(static_cast<unsigned long>(nowT - s_fightStartMs)) + " ms");
                s_fightStartMs = 0;
            }

            g_mouseUpRequested = true;
            s_pawHold = false;

            // Принудительная заморозка статов при CATCH
            FreezePlayerStats();

            uintptr_t meta = 0;
            Il2Cpp::SehReadU64At(w68 + 0x30, meta);
            Logger::Log("[bite] CATCH meta ptr=" + Utils::ToHex(meta));

            if (meta != 0) {
                uintptr_t w28 = 0;
                Il2Cpp::SehReadU64At(meta + 0x28, w28);
                int grams = static_cast<int>(w28 & 0xFFFFFFFF);

                uintptr_t w44 = 0;
                Il2Cpp::SehReadU64At(meta + 0x44, w44);
                int grade = static_cast<int>(w44 & 0xFFFFFFFF);

                std::string species = "<no-name>";
                uintptr_t strPtr = 0;
                Il2Cpp::SehReadU64At(meta + 0x38, strPtr);
                if (strPtr != 0) {
                    std::string s;
                    if (Il2Cpp::ReadIl2CppString(strPtr, s) && !s.empty()) species = s;
                }
                if (species == "<no-name>") {
                    Il2Cpp::SehReadU64At(meta + 0x18, strPtr);
                    if (strPtr != 0) {
                        std::string s;
                        if (Il2Cpp::ReadIl2CppString(strPtr, s) && !s.empty()) species = s;
                    }
                }

                std::string displayName = species;
                const char* dn = SpeciesDisplayName(species.c_str());
                if (dn != nullptr) displayName += " / " + std::string(dn);

                std::string weightStr = std::to_string(grams) + "g";
                if (grams >= 1000) {
                    int kg = grams / 1000;
                    int rem = grams % 1000;
                    std::string remStr = std::to_string(rem);
                    while (remStr.size() < 3) remStr = "0" + remStr;
                    weightStr += " (" + std::to_string(kg) + "." + remStr + " kg)";
                }

                ProcessCatchPassport(species, grams, meta, grade);

                if (grade == 1) {
                    Logger::Log("[catch] FISH: " + displayName + " weight=" + weightStr + " grade=NON-KEEP");
                    if (g_autoReleaseArmed) {
                        g_pendingKey = VK_BACK;
                        g_pendingDueMs = nowT + 800;
                        Logger::Log("[auto] grade=1: auto-RELEASE (Backspace) in 0.8s");
                    }
                }
                else {
                    Logger::Log("[catch] FISH: " + displayName + " weight=" + weightStr +
                        " grade=" + std::to_string(grade));
                    if (s_sessionCatches < 100) {
                        g_pendingKey = VK_SPACE;
                        g_pendingDueMs = nowT + 800;
                        Logger::Log("[auto] grade=" + std::to_string(grade) + ": auto-KEEP (Space) in 0.8s");
                    }
                }

                ++s_sessionCatches;
                if (s_sessionCatches == 90) Logger::Log("[keepnet] WARNING: 90 catches!");
                if (s_sessionCatches == 100) Logger::Log("[keepnet] FULL: 100 catches!");
            }

            if (!s_nmhDumped) {
                s_nmhDumped = true;
                Il2Cpp::DumpObjectFields(w68, "landing", 60);
            }

            s_phase = 0;
            g_phasePublic = 0;
            s_cooldownUntil = nowT + 800;
        }

        if (s_inWater && !inWater) {
            if (s_phase == 1) {
                Logger::Log("[bite] MISS: rig out during pulse window");
                g_missRetrieveRequested = true;
            }
            else if (s_phase == 2) {
                Logger::Log("[bite] ESCAPE: fight ended without landing");
                if (s_fightStartMs != 0) {
                    Logger::Log("[bite] fight lasted " +
                        std::to_string(static_cast<unsigned long>(nowT - s_fightStartMs)) + " ms");
                    s_fightStartMs = 0;
                }
            }
            else if (w68 == 0) Logger::Log("[bite] retrieve: rig out, no bite");

            g_mouseUpRequested = true;
            PawUp("rig out of water");
            s_phase = 0;
            g_phasePublic = 0;
            s_cooldownUntil = nowT + 1000;
        }

        s_prevF64 = f64;
        s_prevRig74 = rig74;
        s_inWater = inWater;
        s_nmh = w68;

        if (g_biteProbeOn) {
            static long s_dumpTick = 0;
            ++s_dumpTick;
            if (s_dumpTick % 6 == 0) {
                char line[1024];
                for (int chunk = 0; chunk < 4; ++chunk) {
                    int pos = sprintf_s(line, sizeof(line), "[pdump] F%d:", chunk);
                    for (int off = 0x48 + chunk * 0x80; off < 0x48 + (chunk + 1) * 0x80 && off <= 0x278; off += 4) {
                        float v = 0.0f;
                        if (!Il2Cpp::SehReadFloatAt(inst + off, v)) continue;
                        int w = sprintf_s(line + pos, sizeof(line) - pos, " %X=%.2f", off, v);
                        if (w <= 0) break;
                        pos += w;
                    }
                    Logger::Log(line);
                }
                for (int chunk = 0; chunk < 4; ++chunk) {
                    int pos = sprintf_s(line, sizeof(line), "[pdump] Q%d:", chunk);
                    for (int off = 0x30 + chunk * 0x80; off < 0x30 + (chunk + 1) * 0x80 && off <= 0x278; off += 8) {
                        uintptr_t w64 = 0;
                        if (!Il2Cpp::SehReadU64At(inst + off, w64)) continue;
                        int w = sprintf_s(line + pos, sizeof(line) - pos, " %X=%llX", off,
                            static_cast<unsigned long long>(w64));
                        if (w <= 0) break;
                        pos += w;
                    }
                    Logger::Log(line);
                }
                if (ptrRig != 0) {
                    int pos = sprintf_s(line, sizeof(line), "[pdump] BOB:");
                    for (int off = 0x50; off <= 0x120; off += 4) {
                        float v = 0.0f;
                        if (!Il2Cpp::SehReadFloatAt(ptrRig + off, v)) continue;
                        int w = sprintf_s(line + pos, sizeof(line) - pos, " %X=%.2f", off, v);
                        if (w <= 0) break;
                        pos += w;
                    }
                    Logger::Log(line);
                }
                if (ptrBobberUIC != 0) {
                    int pos = sprintf_s(line, sizeof(line), "[pdump] BUIC:");
                    for (int off = 0x60; off <= 0x80; off += 4) {
                        float v = 0.0f;
                        if (!Il2Cpp::SehReadFloatAt(ptrBobberUIC + off, v)) continue;
                        int w = sprintf_s(line + pos, sizeof(line) - pos, " %X=%.2f", off, v);
                        if (w <= 0) break;
                        pos += w;
                    }
                    Logger::Log(line);
                }
                long late = InterlockedExchange(&g_spyLateCount, 0);
                long hc = InterlockedExchange(&g_spyHcCount, 0);
                char cnt[256];
                sprintf_s(cnt, sizeof(cnt),
                    "[pdump] CNT lateUp=+%ld hcFix=+%ld phase=%d f64=%.3f rig74=%.3f UIC68=%d UIC69=%d",
                    late, hc, s_phase, f64, rig74, bUIC68 ? 1 : 0, bUIC69 ? 1 : 0);
                Logger::Log(cnt);
            }
        }

        if (n <= 3) {
            Logger::Log("[hook] FishingSet::Update fired #" + std::to_string(n) +
                " this=" + Utils::ToHex(inst));
        }

        typedef void (*OrigFn)(void*);
        OrigFn orig = reinterpret_cast<OrigFn>(g_slots[1].original);
        if (orig != nullptr) orig(self);
    }
}