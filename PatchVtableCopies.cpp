#include "PatchVtableCopies.h"
#include "SehReadU64At.h"
#include "SehWriteU64.h"

namespace RF4::Il2Cpp {
    int PatchVtableCopies(uintptr_t klass, uintptr_t oldPointer, uintptr_t newPointer) {
        int patched = 0;
        if (klass == 0 || oldPointer == 0 || oldPointer == newPointer) return 0;

        // Фикс-часть Il2CppClass + хвост-vtable: 0x2000 байт с запасом
        for (uintptr_t off = 0; off < 0x2000; off += 8) {
            uintptr_t word = 0;
            if (!SehReadU64At(klass + off, word)) continue;
            if (word != oldPointer) continue;

            uintptr_t preRead = 0;
            unsigned long ex = 0, win = 0;
            bool mismatch = false;

            if (SehWriteU64(klass + off, newPointer, oldPointer, preRead, ex, win, mismatch)) {
                ++patched;
            }
        }
        return patched;
    }
}