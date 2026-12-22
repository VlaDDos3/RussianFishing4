#include "HookedFisherFPSUpdate.h"
#include "HookState.h"
#include "FisherFeatureState.h"
#include "SehReadFloatAt.h"
#include "SehReadU64At.h"
#include "SehWriteFloatRaw.h"
#include "GetTransformPosition.h"
#include "Logger.h"
#include "ToHex.h"
#include <Windows.h>
#include <string>

namespace RF4::Cheats {
    void HookedFisherFPSUpdate(void* self) {
        long n = InterlockedIncrement(&g_slots[2].fireCount);
        uintptr_t inst = reinterpret_cast<uintptr_t>(self);

        if (g_fisherInstance != inst) {
            g_fisherInstance = inst;
            g_fisherOriginsSaved = false;
            Logger::Log("[fisher] instance captured: " + Utils::ToHex(inst));
        }

        if (!g_fisherOriginsSaved) {
            float w = 0.0f, r = 0.0f, b = 0.0f, wd = 0.0f;
            bool ok = Il2Cpp::SehReadFloatAt(inst + OFF_WALK_SPEED, w);
            ok = ok && Il2Cpp::SehReadFloatAt(inst + OFF_RUN_SPEED, r);
            ok = ok && Il2Cpp::SehReadFloatAt(inst + OFF_HIGH_BOOTS, b);
            ok = ok && Il2Cpp::SehReadFloatAt(inst + OFF_WADERS, wd);

            if (ok) {
                g_origWalk = w;
                g_origRun = r;
                g_origBoots = b;
                g_origWaders = wd;
                g_fisherOriginsSaved = true;
                Logger::Log("[fisher] origins: walk=" + std::to_string(w) +
                    " run=" + std::to_string(r) +
                    " boots=" + std::to_string(b) +
                    " waders=" + std::to_string(wd));
            }
        }

        if (g_fisherOriginsSaved) {
            unsigned long ex = 0;

            if (g_restorePending) {
                Il2Cpp::SehWriteFloatRaw(inst + OFF_WALK_SPEED, g_origWalk, ex);
                Il2Cpp::SehWriteFloatRaw(inst + OFF_RUN_SPEED, g_origRun, ex);
                Il2Cpp::SehWriteFloatRaw(inst + OFF_HIGH_BOOTS, g_origBoots, ex);
                Il2Cpp::SehWriteFloatRaw(inst + OFF_WADERS, g_origWaders, ex);
                g_restorePending = false;
                Logger::Log("[fisher] originals restored by hook");
            }

            if (g_speedHackOn) {
                Il2Cpp::SehWriteFloatRaw(inst + OFF_WALK_SPEED, g_origWalk * g_speedMult, ex);
                Il2Cpp::SehWriteFloatRaw(inst + OFF_RUN_SPEED, g_origRun * g_speedMult, ex);
            }
            if (g_depthHackOn) {
                Il2Cpp::SehWriteFloatRaw(inst + OFF_HIGH_BOOTS, DEEP_VALUE, ex);
                Il2Cpp::SehWriteFloatRaw(inst + OFF_WADERS, DEEP_VALUE, ex);
            }

            if (g_telemetryOn) {
                static long s_teleTick = 0;
                ++s_teleTick;

                if (s_teleTick % 100 == 0) {
                    uintptr_t tr = 0;
                    float cx = 0.0f, cy = 0.0f, cz = 0.0f;
                    float cw = 0.0f, cr = 0.0f;
                    Il2Cpp::SehReadFloatAt(inst + OFF_WALK_SPEED, cw);
                    Il2Cpp::SehReadFloatAt(inst + OFF_RUN_SPEED, cr);

                    std::string line = "[tele] walk=" + std::to_string(cw) +
                        " run=" + std::to_string(cr);

                    if (Il2Cpp::SehReadU64At(inst + OFF_TRANSFORM, tr) && tr != 0) {
                        unsigned long exPos = 0;
                        if (Il2Cpp::GetTransformPosition(tr, cx, cy, cz, exPos)) {
                            line += " pos=(" + std::to_string(cx) + ", " +
                                std::to_string(cy) + ", " + std::to_string(cz) + ")";
                        }
                        else if (exPos != 0) {
                            line += " pos=FAIL(ex=" + Utils::ToHex(exPos) + ")";
                        }
                        else {
                            line += " pos=ICALL_FAIL";
                        }
                    }
                    else {
                        line += " pos=NO_TRANSFORM";
                    }

                    Logger::Log(line);
                }
            }
        }

        if (n <= 3) {
            Logger::Log("[hook] FisherFPSNew::FixedUpdate fired #" + std::to_string(n) +
                " this=" + Utils::ToHex(inst));
        }

        typedef void (*OrigFn)(void*);
        OrigFn orig = reinterpret_cast<OrigFn>(g_slots[2].original);
        if (orig != nullptr) orig(self);
    }
}