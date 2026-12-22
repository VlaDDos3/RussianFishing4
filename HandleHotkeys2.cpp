#include "HandleHotkeys2.h"
#include "Il2HooksetState.h"
#include "SehReadFloatAt.h"
#include "SehReadU64At.h"
#include "SehWriteFloatAt.h"
#include "FindClass.h"
#include "Logger.h"
#include "ToHex.h"
#include <Windows.h>
#include <cstdio>
#include <cstring>
#include <string>

namespace RF4::Cheats {

    bool g_unbreakableArmed = false;

    static const float WARN_DEFAULT = 1.024999976158142f;   // 0x3F833333
    static const float CRIT_DEFAULT = 1.100000023841858f;   // 0x3F8CCCCD
    static const float PATCH_VALUE = 100.0f;

    static uintptr_t volatile s_warnAddr = 0;
    static uintptr_t volatile s_critAddr = 0;
    static volatile bool s_scanFailed = false;
    static volatile LONG s_scanRunning = 0;
    static volatile bool s_scanCancel = false;

    static unsigned long long s_fightFreezeStartMs = 0;
    static bool s_freezePaused = false;
    static unsigned long long s_lastReassertMs = 0;

    // ===== IL2CPP field API (верификация) =====
    typedef void* (*field_from_name_t)(void*, const char*);
    typedef void (*field_static_get_t)(void*, void*);
    static field_from_name_t s_field_from_name = nullptr;
    static field_static_get_t s_field_static_get = nullptr;
    static void* s_warningField = nullptr;

    static void EnsureFieldApi() {
        if (s_field_from_name) return;
        HMODULE ga = GetModuleHandleA("GameAssembly.dll");
        if (!ga) return;
        s_field_from_name = reinterpret_cast<field_from_name_t>(
            GetProcAddress(ga, "il2cpp_class_get_field_from_name"));
        s_field_static_get = reinterpret_cast<field_static_get_t>(
            GetProcAddress(ga, "il2cpp_field_static_get_value"));
        if (s_field_from_name && s_field_static_get) {
            void* cls = reinterpret_cast<void*>(Il2Cpp::FindClass("RF4.Client.FishingScene", "Rig"));
            if (cls) s_warningField = s_field_from_name(cls, "WarningRodTestFactor");
        }
    }

    static bool ApiGetWarning(float* out) {
        if (!s_field_static_get || !s_warningField) return false;
        __try {
            s_field_static_get(s_warningField, out);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    // ===== запись + верификация одного кандидата =====
    static bool ConfirmPatch(uintptr_t addr) {
        float rb1 = 0.0f, rb2 = 0.0f;
        Il2Cpp::SehWriteFloatAt(addr, PATCH_VALUE, &rb1);
        Il2Cpp::SehWriteFloatAt(addr + 4, PATCH_VALUE, &rb2);
        if (rb1 != PATCH_VALUE || rb2 != PATCH_VALUE) return false;
        float apiVal = 0.0f;
        if (ApiGetWarning(&apiVal) && (apiVal < 99.0f || apiVal > 101.0f)) {
            Il2Cpp::SehWriteFloatAt(addr, WARN_DEFAULT, &rb1);
            Il2Cpp::SehWriteFloatAt(addr + 4, CRIT_DEFAULT, &rb2);
            return false;
        }
        s_warnAddr = addr;
        s_critAddr = addr + 4;
        return true;
    }

    // ===== МГНОВЕННЫЙ резолв: щупаем структуру Il2CppClass в поисках static_fields =====
    static bool TryResolveViaClass() {
        EnsureFieldApi();
        void* cls = reinterpret_cast<void*>(Il2Cpp::FindClass("RF4.Client.FishingScene", "Rig"));
        if (!cls) return false;

        uint32_t wBits = 0, cBits = 0;
        memcpy(&wBits, &WARN_DEFAULT, 4);
        memcpy(&cBits, &CRIT_DEFAULT, 4);

        uintptr_t classBase = reinterpret_cast<uintptr_t>(cls);
        for (uintptr_t off = 0; off <= 0x300; off += 8) {
            uintptr_t p = 0;
            if (!Il2Cpp::SehReadU64At(classBase + off, p)) continue;
            if (p < 0x10000 || p > 0x7FFFFFFFFFFF) continue;
            for (uintptr_t k = 0; k <= 64; k += 4) {
                float fa = 0.0f, fb = 0.0f;
                if (!Il2Cpp::SehReadFloatAt(p + k, fa)) break;
                if (!Il2Cpp::SehReadFloatAt(p + k + 4, fb)) break;
                uint32_t ua = 0, ub = 0;
                memcpy(&ua, &fa, 4);
                memcpy(&ub, &fb, 4);
                if (ua == wBits && ub == cBits) {
                    if (ConfirmPatch(p + k)) {
                        char buf[224];
                        sprintf_s(buf, sizeof(buf),
                            "[unbreak] INSTANT resolve via Rig class struct: statics at %llX (off %llu+%llu)",
                            static_cast<unsigned long long>(s_warnAddr),
                            static_cast<unsigned long long>(off),
                            static_cast<unsigned long long>(k));
                        Logger::Log(buf);
                        return true;
                    }
                }
            }
        }
        return false;
    }

    // ===== диапазон нашей DLL =====
    static bool GetSelfRange(uintptr_t& base, uintptr_t& endOut) {
        HMODULE h = nullptr;
        if (!GetModuleHandleExA(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(&HandleUnbreakable), &h))
            return false;
        auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(h);
        if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
        auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(reinterpret_cast<uintptr_t>(h) + dos->e_lfanew);
        base = reinterpret_cast<uintptr_t>(h);
        endOut = base + nt->OptionalHeader.SizeOfImage;
        return true;
    }

    // ===== скан региона (fallback) =====
    static int ScanRegion(uintptr_t b, uintptr_t e, uintptr_t* out, int count, int maxOut) {
        __try {
            uint32_t wBits = 0, cBits = 0;
            memcpy(&wBits, &WARN_DEFAULT, 4);
            memcpy(&cBits, &CRIT_DEFAULT, 4);
            const uint32_t* p = reinterpret_cast<const uint32_t*>(b);
            const uint32_t* pend = reinterpret_cast<const uint32_t*>(e - 4);
            for (; p + 1 <= pend; ++p) {
                if (p[0] == wBits && p[1] == cBits) {
                    out[count++] = reinterpret_cast<uintptr_t>(p);
                    if (count >= maxOut) break;
                }
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        return count;
    }

    struct CandList { uintptr_t v[16] = {}; int n = 0; };

    static void CollectCandidates(CandList& out, bool& cancelled) {
        uintptr_t selfBase = 0, selfEnd = 0;
        bool haveSelf = GetSelfRange(selfBase, selfEnd);

        SYSTEM_INFO si = {};
        GetSystemInfo(&si);
        uintptr_t addr = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
        uintptr_t maxAddr = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);
        unsigned long long scannedBytes = 0;
        unsigned long long nextLogMb = 256;

        while (addr < maxAddr && out.n < 16) {
            if (s_scanCancel || !g_unbreakableArmed) { cancelled = true; return; }
            MEMORY_BASIC_INFORMATION mbi = {};
            if (VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof(mbi)) == 0) break;
            uintptr_t rb = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
            uintptr_t re = rb + mbi.RegionSize;

            bool usable = (mbi.State == MEM_COMMIT) &&
                (mbi.Type == MEM_PRIVATE) &&
                !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
                (mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY));

            if (usable && re > rb + 8 && (re - rb) <= (512ull << 20)) {
                bool overlapSelf = haveSelf && (rb < selfEnd) && (re > selfBase);
                if (!overlapSelf) {
                    out.n = ScanRegion(rb, re, out.v, out.n, 16);
                    scannedBytes += (re - rb);
                }
            }

            unsigned long long mb = scannedBytes >> 20;
            if (mb >= nextLogMb) {
                char b[128];
                sprintf_s(b, sizeof(b), "[unbreak] scan progress: %llu MB (private writable)", mb);
                Logger::Log(b);
                nextLogMb += 256;
            }
            addr = re;
        }
    }

    static DWORD WINAPI ScanThread(LPVOID) {
        EnsureFieldApi();
        CandList list;
        bool cancelled = false;
        CollectCandidates(list, cancelled);
        if (cancelled) {
            Logger::Log("[unbreak] scan cancelled (F2 off while scanning)");
            InterlockedExchange(&s_scanRunning, 0);
            return 0;
        }

        char buf[192];
        sprintf_s(buf, sizeof(buf), "[unbreak] scan done: %d candidate(s)", list.n);
        Logger::Log(buf);
        if (list.n == 0) {
            s_scanFailed = true;
            Beep(300, 300);
            InterlockedExchange(&s_scanRunning, 0);
            return 0;
        }

        for (int i = 0; i < list.n; ++i) {
            if (!g_unbreakableArmed) break;
            if (ConfirmPatch(list.v[i])) {
                sprintf_s(buf, sizeof(buf),
                    "[unbreak] PATCHED cand #%d at %llX (apiVerify=yes)",
                    i, static_cast<unsigned long long>(s_warnAddr));
                Logger::Log(buf);
                for (int k = 0; k < list.n; ++k) {
                    if (k == i) continue;
                    float r1 = 0.0f, r2 = 0.0f;
                    Il2Cpp::SehWriteFloatAt(list.v[k], WARN_DEFAULT, &r1);
                    Il2Cpp::SehWriteFloatAt(list.v[k] + 4, CRIT_DEFAULT, &r2);
                }
                Beep(1400, 120);
                Beep(1800, 120);
                InterlockedExchange(&s_scanRunning, 0);
                return 0;
            }
        }

        Logger::Log("[unbreak] SCAN FAILED: no candidate confirmed");
        s_scanFailed = true;
        Beep(300, 300);
        InterlockedExchange(&s_scanRunning, 0);
        return 0;
    }

    static void StartScanIfNeeded() {
        if (s_warnAddr != 0 || s_scanFailed) return;
        if (InterlockedCompareExchange(&s_scanRunning, 1, 0) != 0) return;
        s_scanCancel = false;
        Logger::Log("[unbreak] starting BACKGROUND scan for Rig statics (cheat thread not blocked)...");
        HANDLE h = CreateThread(nullptr, 0, ScanThread, nullptr, 0, nullptr);
        if (!h) {
            InterlockedExchange(&s_scanRunning, 0);
            s_scanFailed = true;
        }
        else {
            CloseHandle(h);
        }
    }

    // ===== clamp натяжения лески (Rig+0x74) =====
    static void FreezeLineTension() {
        if (g_rigInstance == 0) return;
        uintptr_t ptrRig = 0;
        Il2Cpp::SehReadU64At(g_rigInstance + 0x48, ptrRig);
        if (ptrRig == 0) return;
        float cur = 0.0f;
        Il2Cpp::SehReadFloatAt(ptrRig + 0x74, cur);
        const float SAFE_LIMIT = 0.40f;
        if (cur > SAFE_LIMIT) {
            float rb = 0.0f;
            Il2Cpp::SehWriteFloatAt(ptrRig + 0x74, SAFE_LIMIT, &rb);
        }
    }

    // ===== тиковый обработчик =====
    void HandleUnbreakable() {
        if (!g_unbreakableArmed) return;
        unsigned long long nowMs = GetTickCount64();

        StartScanIfNeeded();

        uintptr_t wa = s_warnAddr, ca = s_critAddr;
        if (wa != 0 && nowMs - s_lastReassertMs >= 500) {
            s_lastReassertMs = nowMs;
            float rb = 0.0f;
            Il2Cpp::SehWriteFloatAt(wa, PATCH_VALUE, &rb);
            if (rb != PATCH_VALUE) {
                Logger::Log("[unbreak] statics address invalid, rescanning");
                s_warnAddr = 0;
                s_critAddr = 0;
                s_scanFailed = false;
            }
            else {
                Il2Cpp::SehWriteFloatAt(ca, PATCH_VALUE, &rb);
            }
        }

        if (g_phasePublic == 2) {
            if (s_fightFreezeStartMs == 0) s_fightFreezeStartMs = nowMs;
            if (!s_freezePaused) {
                if (nowMs - s_fightFreezeStartMs > 60000) {
                    s_freezePaused = true;
                    Logger::Log("[unbreak] line freeze paused after 60s safety timeout");
                }
                else {
                    FreezeLineTension();
                }
            }
        }
        else {
            if (s_fightFreezeStartMs != 0) {
                s_fightFreezeStartMs = 0;
                if (s_freezePaused) {
                    s_freezePaused = false;
                    Logger::Log("[unbreak] line freeze re-armed (new fight)");
                }
            }
        }
    }

    // ===== тумблер F2 =====
    void UnbreakableToggle() {
        g_unbreakableArmed = !g_unbreakableArmed;
        if (g_unbreakableArmed) {
            s_scanCancel = false;
            Beep(1000, 80);
            if (s_warnAddr != 0) {
                float rb = 0.0f;
                Il2Cpp::SehWriteFloatAt(s_warnAddr, PATCH_VALUE, &rb);
                Il2Cpp::SehWriteFloatAt(s_critAddr, PATCH_VALUE, &rb);
                Logger::Log("[unbreak] ON: rod thresholds = 100.0, line clamp armed (instant, addr cached)");
                Beep(1400, 120);
            }
            else if (TryResolveViaClass()) {
                Logger::Log("[unbreak] ON: rod thresholds = 100.0, line clamp armed (instant resolve)");
                Beep(1400, 120);
            }
            else {
                Logger::Log("[unbreak] ON: arming, background scan as fallback");
                StartScanIfNeeded();
            }
        }
        else {
            s_scanCancel = true;
            if (s_warnAddr != 0) {
                float rb = 0.0f;
                Il2Cpp::SehWriteFloatAt(s_warnAddr, WARN_DEFAULT, &rb);
                Il2Cpp::SehWriteFloatAt(s_critAddr, CRIT_DEFAULT, &rb);
                Logger::Log("[unbreak] OFF: rod thresholds restored to 1.025 / 1.10");
            }
            else {
                Logger::Log("[unbreak] OFF (nothing patched yet)");
            }
            s_fightFreezeStartMs = 0;
            s_freezePaused = false;
            Beep(700, 120);
        }
    }
}