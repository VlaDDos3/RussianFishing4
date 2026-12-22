#pragma once
#include <cstdint>

namespace RF4::Cheats {
    extern long g_spyLateCount;
    extern long g_spyHcCount;

    void Il2HooksetScan();
    bool Il2SpyInstalled();
    bool Il2SpyInstall();
    bool Il2StatsHookInstall();
    void Il2SpyRemove();
}