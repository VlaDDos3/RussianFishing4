#include "RunFieldTests.h"
#include "ReadStaticFloat.h"
#include "ReadStaticU64.h"
#include "DumpClassFields.h"
#include "Logger.h"
#include "ToHex.h"
#include <cmath>
#include <string>

namespace RF4::Il2Cpp {
    void RunFieldTests() {
        Logger::Log("--- v0.4 field tests start ---");

        // 1) Читаем static float из HitController (пороги поклёвки из дампа)
        float f1 = 0.0f;
        if (ReadStaticFloat("RF4.Client.FishingScene", "HitController", "imdimlembel", f1)) {
            Logger::Log("[test] HitController::imdimlembel = " + std::to_string(f1) +
                (std::fabs(f1 - 0.2f) < 1e-6 ? " => MATCH dump(0.2)" : " => unexpected!"));
        }

        float f2 = 0.0f;
        if (ReadStaticFloat("RF4.Client.FishingScene", "HitController", "laenmladmdl", f2)) {
            Logger::Log("[test] HitController::laenmladmdl = " + std::to_string(f2) +
                (std::fabs(f2 - 0.7f) < 1e-6 ? " => MATCH dump(0.7)" : " => unexpected!"));
        }

        // 2) Указатель синглтона GameController (живой объект игры)
        uintptr_t gc = 0;
        if (ReadStaticU64("RF4.Client", "GameController", "ellmppcbkao", gc)) {
            Logger::Log("[test] GameController singleton = " + Utils::ToHex(gc) +
                (gc != 0 ? " (alive)" : " (null - нормально для главного меню)"));
        }

        // 3) Дамп instance-смещений: сверяем с dump.cs
        DumpClassFields("RF4.VTULib.Boids", "FlocksSpawner");

        Logger::Log("--- v0.4 field tests end ---");
    }
}