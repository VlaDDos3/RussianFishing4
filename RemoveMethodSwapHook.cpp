#include "RemoveMethodSwapHook.h"
#include "SehWriteU64.h"
#include "PatchVtableCopies.h"
#include "Logger.h"
#include "ToHex.h"
#include <string>

namespace RF4::Il2Cpp {
    bool RemoveMethodSwapHook(uintptr_t klass, uintptr_t methodInfo,
        uintptr_t expectedCurrent, uintptr_t originalPointer) {

        if (methodInfo == 0) return false;

        uintptr_t preRead = 0;
        unsigned long ex = 0, win = 0;
        bool mismatch = false;

        bool ok = SehWriteU64(methodInfo, originalPointer, expectedCurrent, preRead, ex, win, mismatch);
        if (!ok) {
            Logger::Log("[hook] remove FAILED ex=" + Utils::ToHex(ex) +
                " win=" + std::to_string(win) + (mismatch ? " pre-mismatch (hook already gone?)" : ""));
            return false;
        }

        int vt = PatchVtableCopies(klass, expectedCurrent, originalPointer);

        Logger::Log("[hook] swap removed: MethodInfo=" + Utils::ToHex(methodInfo) +
            " restored=" + Utils::ToHex(originalPointer) +
            " vtable copies restored=" + std::to_string(vt));
        return true;
    }
}