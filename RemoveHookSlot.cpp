#include "RemoveHookSlot.h"
#include "RemoveMethodSwapHook.h"
#include "Logger.h"
#include <string>

namespace RF4::Cheats {
    void RemoveHookSlot(HookSlot& slot) {
        if (!slot.installed) return;

        Il2Cpp::RemoveMethodSwapHook(slot.klass, slot.methodInfo, slot.hookFn, slot.original);
        Logger::Log("[hook] slot " + std::string(slot.label) +
            " removed, total fires=" + std::to_string(slot.fireCount));
        slot.installed = false;
    }
}