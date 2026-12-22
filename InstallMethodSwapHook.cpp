#include "InstallMethodSwapHook.h"
#include "SehReadU64At.h"
#include "SehWriteU64.h"
#include "PatchVtableCopies.h"
#include "Logger.h"
#include "ToHex.h"
#include <string>

namespace RF4::Il2Cpp {
    bool InstallMethodSwapHook(uintptr_t klass, uintptr_t methodInfo,
        uintptr_t newPointer, uintptr_t& outOriginal) {

        outOriginal = 0;
        if (methodInfo == 0) return false;

        uintptr_t pre = 0;
        if (!SehReadU64At(methodInfo, pre)) {
            Logger::Log("[hook] cannot read MethodInfo->methodPointer");
            return false;
        }
        outOriginal = pre;

        uintptr_t preRead2 = 0;
        unsigned long ex = 0, win = 0;
        bool mismatch = false;

        bool ok = SehWriteU64(methodInfo, newPointer, pre, preRead2, ex, win, mismatch);
        if (!ok) {
            Logger::Log("[hook] install FAILED ex=" + Utils::ToHex(ex) +
                " win=" + std::to_string(win) + (mismatch ? " pre-mismatch" : ""));
            return false;
        }

        // Главное дополнение v0.6.1: патчим копии указателя в vtable класса
        int vt = PatchVtableCopies(klass, pre, newPointer);

        Logger::Log("[hook] swap installed: MethodInfo=" + Utils::ToHex(methodInfo) +
            " orig=" + Utils::ToHex(pre) +
            " new=" + Utils::ToHex(newPointer) +
            " vtable copies patched=" + std::to_string(vt));
        return true;
    }
}