#include "HookedFogUpdate.h"
#include "HookState.h"
#include "Logger.h"
#include "ToHex.h"
#include <Windows.h>
#include <string>

namespace RF4::Cheats {
    void HookedFogUpdate(void* self) {
        long n = InterlockedIncrement(&g_slots[1].fireCount);
        if (n <= 3) {
            Logger::Log("[hook] DynamicFogManager::Update fired #" + std::to_string(n) +
                " this=" + Utils::ToHex(reinterpret_cast<uintptr_t>(self)));
        }
        typedef void (*OrigFn)(void*);
        OrigFn orig = reinterpret_cast<OrigFn>(g_slots[1].original);
        if (orig != nullptr) orig(self);
    }
}