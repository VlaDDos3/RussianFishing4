#include "Il2HooksetState.h"
#include "SehReadU64At.h"
#include <Windows.h>

namespace RF4::Cheats {

    // ===== bite engine / bot state =====
    // НЕ определяем здесь: определения живут в AutoReleaseState.cpp / BiteProbeState.cpp.
    // В хедере они объявлены как extern — этого достаточно.

    // ===== виджет шкал (неголодайка) =====
    uintptr_t g_statsWidget = 0;

    // ===== IL2 hookset =====
    Il2MethodSlot g_il2Table[64];
    int g_il2Count = 0;
    bool g_il2ScanOk = false;
    unsigned long long g_il2BadMask = 0;
    int g_il2CalIdx = 0;
    int g_il2FoundIdx = -1;
    uintptr_t g_il2GaBase = 0;
    bool g_il2HookArmed = false;
    uintptr_t g_il2Controller = 0;

    void Il2ResolveController(uintptr_t rigInstance) {
        if (rigInstance == 0) return;
        uintptr_t ctrl = 0;
        if (Il2Cpp::SehReadU64At(rigInstance + 0x1D0, ctrl) && ctrl != 0) {
            g_il2Controller = ctrl;
        }
    }

    static void* ResolveSelf(void* self, const Il2MethodSlot& s) {
        if (s.selfOverride == SELF_CONTROLLER) {
            uintptr_t rig = reinterpret_cast<uintptr_t>(self);
            uintptr_t ctrl = 0;
            if (!Il2Cpp::SehReadU64At(rig + 0x1D0, ctrl) || ctrl == 0) {
                ctrl = g_il2Controller;
            }
            return reinterpret_cast<void*>(ctrl);
        }
        return self;
    }

    bool Il2InvokeNone(void* self, int idx) {
        if (idx < 0 || idx >= g_il2Count) return false;
        const Il2MethodSlot& s = g_il2Table[idx];
        if (s.ptr == 0) return false;
        void* target = ResolveSelf(self, s);
        if (target == nullptr) return false;
        typedef void (*Fn0)(void*);
        Fn0 f = reinterpret_cast<Fn0>(s.ptr);
        __try {
            f(target);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    bool Il2InvokeBool(void* self, int idx, bool b) {
        if (idx < 0 || idx >= g_il2Count) return false;
        const Il2MethodSlot& s = g_il2Table[idx];
        if (s.ptr == 0) return false;
        void* target = ResolveSelf(self, s);
        if (target == nullptr) return false;
        typedef bool (*Fn1)(void*, bool);
        Fn1 f = reinterpret_cast<Fn1>(s.ptr);
        __try {
            return f(target, b);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    bool Il2InvokeBoolKey(void* self, int idx, bool b, int key) {
        if (idx < 0 || idx >= g_il2Count) return false;
        const Il2MethodSlot& s = g_il2Table[idx];
        if (s.ptr == 0) return false;
        void* target = ResolveSelf(self, s);
        if (target == nullptr) return false;
        typedef bool (*Fn2)(void*, bool, int);
        Fn2 f = reinterpret_cast<Fn2>(s.ptr);
        __try {
            return f(target, b, key);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }
}