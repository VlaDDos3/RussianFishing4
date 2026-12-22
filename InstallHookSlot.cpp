#include "InstallHookSlot.h"
#include "FindClass.h"
#include "FindMethodInfo.h"
#include "InstallMethodSwapHook.h"
#include "Logger.h"
#include <string>

namespace RF4::Cheats {
    bool InstallHookSlot(HookSlot& slot, const char* ns, const char* cls,
        const char* method, int argCount, uintptr_t newPointer) {

        uintptr_t klass = Il2Cpp::FindClass(ns, cls);
        uintptr_t info = Il2Cpp::FindMethodInfo(ns, cls, method, argCount);

        if (klass == 0 || info == 0) {
            Logger::Log("[hook] slot " + std::string(slot.label) + ": target not found, skip");
            return false;
        }

        uintptr_t orig = 0;
        if (!Il2Cpp::InstallMethodSwapHook(klass, info, newPointer, orig)) {
            Logger::Log("[hook] slot " + std::string(slot.label) + ": install failed");
            return false;
        }

        slot.klass = klass;
        slot.methodInfo = info;
        slot.original = orig;
        slot.hookFn = newPointer;
        slot.fireCount = 0;
        slot.installed = true;
        return true;
    }
}