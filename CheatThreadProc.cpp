#include "CheatThreadProc.h"
#include "CheatThreadState.h"
#include "Logger.h"
#include "GetModuleBase.h"
#include "ModuleScanner.h"
#include "ToHex.h"
#include "Il2CppApi.h"
#include "InitTransformIcalls.h"
#include "AttachIl2CppThread.h"
#include "DetachIl2CppThread.h"
#include "VerifyDumpRva.h"
#include "RunFieldTests.h"
#include "DumpClassFields.h"
#include "DumpClassMethods.h"
#include "HandleHotkeys.h"
#include "RestoreTweaks.h"
#include "HookState.h"
#include "RemoveHookSlot.h"
#include "FisherFeatureState.h"
#include "AutoReleaseState.h"
#include "Il2HooksetState.h"
#include "SehWriteFloatRaw.h"
#include "OverlayWindow.h"
#include "GameInputHook.h"
#include <cstdio>
#include <string>

namespace RF4::Core {

    DWORD WINAPI CheatThreadProc(LPVOID lpParam) {
        Logger::Initialize(L"rf4_cheater_log.txt");
        Logger::Log("=== RF4 Cheater v0.17 ===");
        Logger::Log("Cheat thread started. PID=" + std::to_string(GetCurrentProcessId()));
        Logger::Log("HOME = menu | F6 hook | Insert auto-hook | Del auto-release | End IL2-hookset | F7/F9 speed | F10 tele | F11 probe.");
        Logger::Log("Heartbeat [beat] every 5s. Overlay is click-through phantom now.");

        OverlayCreate();
        OverlaySetText("RF4 Cheater v0.17\r\nstarting...");

        uintptr_t gameAssembly = 0;
        uintptr_t monoBase = 0;
        for (int i = 0; i < 60; ++i) {
            gameAssembly = Modules::GetModuleBase(L"GameAssembly.dll");
            monoBase = Modules::GetModuleBase(L"mono-2.0-bdwgc.dll");
            if (monoBase == 0) {
                monoBase = Modules::GetModuleBase(L"mono.dll");
            }
            if (gameAssembly != 0 || monoBase != 0) break;
            Sleep(500);
        }

        uintptr_t unityPlayer = Modules::GetModuleBase(L"UnityPlayer.dll");

        Logger::Log("UnityPlayer.dll base: " +
            (unityPlayer ? Utils::ToHex(unityPlayer) : std::string("NOT FOUND")));
        Logger::Log("GameAssembly.dll base: " +
            (gameAssembly ? Utils::ToHex(gameAssembly) : std::string("NOT FOUND")));
        Logger::Log("Mono runtime base: " +
            (monoBase ? Utils::ToHex(monoBase) : std::string("NOT FOUND")));

        if (gameAssembly != 0) {
            Logger::Log("BACKEND DETECTED: IL2CPP (GameAssembly.dll). RVA from dump.cs = base + RVA.");

            if (Il2Cpp::InitIl2CppApi()) {
                Il2Cpp::AttachIl2CppThread();
                Il2Cpp::VerifyDumpRva();
                Il2Cpp::RunFieldTests();
                Il2Cpp::InitTransformIcalls();

                Il2Cpp::DumpClassFields("RF4.Client.FishingScene", "Fish");
                Il2Cpp::DumpClassFields("RF4.Client.FishingScene", "RodRestController");
                Il2Cpp::DumpClassMethods("RF4.Client.FishingScene", "FishingSet");
                Il2Cpp::DumpClassMethods("RF4.Client.FishingScene", "HitController");
                Il2Cpp::DumpClassMethods("RF4.Client.FishingScene", "FisherFPSNew");
            }
            else {
                Logger::Log("IL2CPP API init failed - skip verification.");
            }
        }
        else if (monoBase != 0) {
            Logger::Log("BACKEND DETECTED: Mono.");
        }
        else {
            Logger::Log("BACKEND: UNKNOWN.");
        }

        Modules::ScanAndLogModules();

        InstallGameInputHook();

        g_cheatRunning = true;
        Logger::Log("Cheat thread entering idle loop.");

        int loopCounter = 0;
        while (g_cheatRunning) {
            Cheats::HandleHotkeys();
            OverlayPump();

            if (loopCounter % 10 == 0) {
                const char* il2Status;
                if (!Cheats::g_il2HookArmed) {
                    il2Status = "off (paw hookset)";
                }
                else if (Cheats::g_il2FoundIdx >= 0) {
                    il2Status = "WINNER locked (memory hooks)";
                }
                else {
                    il2Status = "CALIBRATING (no paw in window)";
                }
                char buf[640];
                sprintf_s(buf, sizeof(buf),
                    "RF4 Cheater v0.17  [HOME]=menu\r\n"
                    "AUTO-HOOK (Insert): %s\r\n"
                    "AUTO-RELEASE (Del): %s\r\n"
                    "IL2-HOOK (End): %s\r\n"
                    "hooked: %d | kept: %d | released: %d\r\n"
                    "overlay = click-through phantom",
                    Cheats::g_autoHookArmed ? "ARMED" : "off",
                    Cheats::g_autoReleaseArmed ? "ARMED" : "off",
                    il2Status,
                    Cheats::g_sessionHooked, Cheats::g_sessionAutoKept, Cheats::g_sessionReleased);
                OverlaySetText(buf);
            }

            Sleep(100);

            ++loopCounter;
            if (loopCounter % 50 == 0) {
                Logger::Log("[beat] alive, loops=" + std::to_string(loopCounter));
            }
        }

        if (Cheats::g_fisherOriginsSaved &&
            (Cheats::g_speedHackOn || Cheats::g_depthHackOn || Cheats::g_restorePending)) {
            Cheats::g_speedHackOn = false;
            Cheats::g_depthHackOn = false;
            Cheats::g_restorePending = true;
            Sleep(200);
        }

        for (int i = 0; i < 3; ++i) {
            Cheats::RemoveHookSlot(Cheats::g_slots[i]);
        }

        if (Cheats::g_restorePending && Cheats::g_fisherOriginsSaved && Cheats::g_fisherInstance != 0) {
            unsigned long ex = 0;
            Il2Cpp::SehWriteFloatRaw(Cheats::g_fisherInstance + Cheats::OFF_WALK_SPEED, Cheats::g_origWalk, ex);
            Il2Cpp::SehWriteFloatRaw(Cheats::g_fisherInstance + Cheats::OFF_RUN_SPEED, Cheats::g_origRun, ex);
            Il2Cpp::SehWriteFloatRaw(Cheats::g_fisherInstance + Cheats::OFF_HIGH_BOOTS, Cheats::g_origBoots, ex);
            Il2Cpp::SehWriteFloatRaw(Cheats::g_fisherInstance + Cheats::OFF_WADERS, Cheats::g_origWaders, ex);
            Cheats::g_restorePending = false;
            Logger::Log("[fisher] fallback direct restore done");
        }

        Cheats::RestoreTweaks();

        if (gameAssembly != 0) {
            Il2Cpp::DetachIl2CppThread();
        }

        UninstallGameInputHook();
        OverlayDestroy();
        Logger::Log("Cheat thread exiting cleanly.");
        return 0;
    }
}