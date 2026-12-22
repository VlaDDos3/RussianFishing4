#include "Il2HooksetScan.h"
#include "Il2HooksetState.h"
#include "SehReadU64At.h"
#include "GetObjectName.h"
#include "FindClass.h"
#include "FindMethodInfo.h"
#include "InstallMethodSwapHook.h"
#include "RemoveMethodSwapHook.h"
#include "AutoReleaseState.h"
#include "Logger.h"
#include "ToHex.h"
#include <Windows.h>
#include <cstring>
#include <cstdio>
#include <string>

namespace RF4::Cheats {

    typedef void* (*domain_get_t)();
    typedef void* (*domain_assemblies_t)(void*, uint32_t*);
    typedef void* (*assembly_get_image_t)(void*);
    typedef const char* (*image_get_name_t)(void*);
    typedef void* (*class_from_name_t)(void*, const char*, const char*);
    typedef void* (*class_get_methods_t)(void*, void**);
    typedef const char* (*method_get_name_t)(void*);
    typedef uint32_t(*method_get_param_count_t)(void*);
    typedef void* (*object_get_class_t)(void*);
    typedef const char* (*class_get_name_t)(void*);
    typedef void* (*class_get_fields_t)(void*, void**);
    typedef const char* (*field_get_name_t)(void*);
    typedef uint32_t(*field_get_offset_t)(void*);
    typedef uint32_t(*field_get_flags_t)(void*);

    extern uintptr_t g_rigInstance; // из HookState

    long g_spyLateCount = 0;
    long g_spyHcCount = 0;

    static bool IsExcluded(const char* n) {
        return std::strcmp(n, "Update") == 0 ||
            std::strcmp(n, "LateUpdate") == 0 ||
            std::strcmp(n, "FixedUpdate") == 0 ||
            std::strcmp(n, "Start") == 0 ||
            std::strcmp(n, "Awake") == 0 ||
            std::strcmp(n, "OnEnable") == 0 ||
            std::strcmp(n, "OnDisable") == 0 ||
            std::strcmp(n, "OnDestroy") == 0 ||
            std::strcmp(n, ".ctor") == 0;
    }

    static void CopyName(char* dst, size_t dstSize, const char* src, const char* prefix) {
        size_t k = 0;
        if (prefix != nullptr) {
            for (size_t p = 0; prefix[p] != '\0' && k + 1 < dstSize; ++p) dst[k++] = prefix[p];
        }
        for (size_t s = 0; src[s] != '\0' && k + 1 < dstSize; ++s) dst[k++] = src[s];
        dst[k] = '\0';
    }

    // ================= SPY-ХУКИ =================
    struct SpySlot {
        uintptr_t klass = 0;
        uintptr_t mi = 0;
        uintptr_t orig = 0;
        uintptr_t hookFn = 0;
        bool installed = false;
    };
    static SpySlot s_spy[16];  // 16 слотов (0-15)
    static bool s_spyAny = false;

    static void SpyLog(const char* base) {
        char b[256];
        sprintf_s(b, sizeof(b), "%s phase=%d t=%lums", base, g_phasePublic,
            static_cast<unsigned long>(GetTickCount64() % 100000));
        Logger::Log(b);
    }

    // === Старые трамплины (0-6) ===
    static void T_ilodafeomao(void* self) {
        SpyLog("[spy2] UIC::ilodafeomao()");
        typedef void (*F)(void*);
        F o = reinterpret_cast<F>(s_spy[0].orig);
        if (o) o(self);
    }
    static void T_idkphhcfgjo(void* self) {
        SpyLog("[spy2] UIC::idkphhcfgjo()");
        typedef void (*F)(void*);
        F o = reinterpret_cast<F>(s_spy[1].orig);
        if (o) o(self);
    }
    static bool T_memkiiiciji(void* self, bool b, int key) {
        char base[192];
        sprintf_s(base, sizeof(base), "[spy2] UIC::memkiiiciji(bool=%d,key=%d)", b ? 1 : 0, key);
        SpyLog(base);
        typedef bool (*F)(void*, bool, int);
        F o = reinterpret_cast<F>(s_spy[2].orig);
        return o ? o(self, b, key) : false;
    }
    static bool T_nohhnpacafb(void* self, bool b, int key) {
        char base[192];
        sprintf_s(base, sizeof(base), "[spy2] UIC::nohhnpacafb(bool=%d,key=%d)", b ? 1 : 0, key);
        SpyLog(base);
        typedef bool (*F)(void*, bool, int);
        F o = reinterpret_cast<F>(s_spy[3].orig);
        return o ? o(self, b, key) : false;
    }
    static bool T_kncfdcigbkh(void* self) {
        SpyLog("[spy2] UIC::kncfdcigbkh()");
        typedef bool (*F)(void*);
        F o = reinterpret_cast<F>(s_spy[4].orig);
        return o ? o(self) : false;
    }
    static void T_hcFixed(void* self) {
        InterlockedIncrement(&g_spyHcCount);
        typedef void (*F)(void*);
        F o = reinterpret_cast<F>(s_spy[5].orig);
        if (o) o(self);
    }
    static void T_lateUpdate(void* self) {
        InterlockedIncrement(&g_spyLateCount);
        typedef void (*F)(void*);
        F o = reinterpret_cast<F>(s_spy[6].orig);
        if (o) o(self);
    }

    // === BobberRigUserInputController (7-9) ===
    static void T_bobber_poohmfbmjaa(void* self, bool a, bool b) {
        char base[192];
        sprintf_s(base, sizeof(base), "[spy2] BobberUIC::poohmfbmjaa(%d, %d)", a ? 1 : 0, b ? 1 : 0);
        SpyLog(base);
        typedef void (*F)(void*, bool, bool);
        F o = reinterpret_cast<F>(s_spy[7].orig);
        if (o) o(self, a, b);
    }
    static void T_bobber_idkphhcfgjo(void* self) {
        SpyLog("[spy2] BobberUIC::idkphhcfgjo()");
        typedef void (*F)(void*);
        F o = reinterpret_cast<F>(s_spy[8].orig);
        if (o) o(self);
    }
    static void T_bobber_ilodafeomao(void* self) {
        SpyLog("[spy2] BobberUIC::ilodafeomao()");
        typedef void (*F)(void*);
        F o = reinterpret_cast<F>(s_spy[9].orig);
        if (o) o(self);
    }

    // === kcolbodghlk (10-14) ===
    static bool T_kc_jdffjhednal(void* self, bool ok, int code) {
        char base[192];
        sprintf_s(base, sizeof(base), "[spy2] kc::jdffjhednal(ok=%d,code=%d)", ok ? 1 : 0, code);
        SpyLog(base);
        typedef bool (*F)(void*, bool, int);
        F o = reinterpret_cast<F>(s_spy[10].orig);
        return o ? o(self, ok, code) : false;
    }
    static bool T_kc_glpmmafocnn(void* self, bool ok, int code) {
        char base[192];
        sprintf_s(base, sizeof(base), "[spy2] kc::glpmmafocnn(ok=%d,code=%d)", ok ? 1 : 0, code);
        SpyLog(base);
        typedef bool (*F)(void*, bool, int);
        F o = reinterpret_cast<F>(s_spy[11].orig);
        return o ? o(self, ok, code) : false;
    }
    static bool T_kc_fmjlmmpimjd(void* self, bool ok, int code) {
        char base[192];
        sprintf_s(base, sizeof(base), "[spy2] kc::fmjlmmpimjd(ok=%d,code=%d)", ok ? 1 : 0, code);
        SpyLog(base);
        typedef bool (*F)(void*, bool, int);
        F o = reinterpret_cast<F>(s_spy[12].orig);
        return o ? o(self, ok, code) : false;
    }
    static bool T_kc_imjpphjjpic(void* self, bool ok, int code) {
        char base[192];
        sprintf_s(base, sizeof(base), "[spy2] kc::imjpphjjpic(ok=%d,code=%d)", ok ? 1 : 0, code);
        SpyLog(base);
        typedef bool (*F)(void*, bool, int);
        F o = reinterpret_cast<F>(s_spy[13].orig);
        return o ? o(self, ok, code) : false;
    }
    static bool T_kc_bnofjganehb(void* self, bool ok, int code) {
        char base[192];
        sprintf_s(base, sizeof(base), "[spy2] kc::bnofjganehb(ok=%d,code=%d)", ok ? 1 : 0, code);
        SpyLog(base);
        typedef bool (*F)(void*, bool, int);
        F o = reinterpret_cast<F>(s_spy[14].orig);
        return o ? o(self, ok, code) : false;
    }

    // === RHUDPlayerParamsWidget::Update (15): захват виджета шкал ===
    static void T_params_update(void* self) {
        uintptr_t p = reinterpret_cast<uintptr_t>(self);
        if (g_statsWidget != p) {
            g_statsWidget = p;
            Logger::Log("[stats] RHUDPlayerParamsWidget (re)captured: " + Utils::ToHex(p));
        }
        typedef void (*F)(void*);
        F o = reinterpret_cast<F>(s_spy[15].orig);
        if (o) o(self);
    }

    struct SpyDef { const char* ns; const char* cls; const char* m; int a; uintptr_t fn; };
    static const SpyDef kSpyDefs[16] = {
        { "RF4.Client.FishingScene", "FishingSetUserInputController", "ilodafeomao", 0, reinterpret_cast<uintptr_t>(&T_ilodafeomao) },
        { "RF4.Client.FishingScene", "FishingSetUserInputController", "idkphhcfgjo", 0, reinterpret_cast<uintptr_t>(&T_idkphhcfgjo) },
        { "RF4.Client.FishingScene", "FishingSetUserInputController", "memkiiiciji", 2, reinterpret_cast<uintptr_t>(&T_memkiiiciji) },
        { "RF4.Client.FishingScene", "FishingSetUserInputController", "nohhnpacafb", 2, reinterpret_cast<uintptr_t>(&T_nohhnpacafb) },
        { "RF4.Client.FishingScene", "FishingSetUserInputController", "kncfdcigbkh", 0, reinterpret_cast<uintptr_t>(&T_kncfdcigbkh) },
        { "RF4.Client.FishingScene", "HitController", "FixedUpdate", 0, reinterpret_cast<uintptr_t>(&T_hcFixed) },
        { "RF4.Client.FishingScene", "FishingSet", "LateUpdate", 0, reinterpret_cast<uintptr_t>(&T_lateUpdate) },
        { "RF4.Client.FishingScene", "BobberRigUserInputController", "poohmfbmjaa", 2, reinterpret_cast<uintptr_t>(&T_bobber_poohmfbmjaa) },
        { "RF4.Client.FishingScene", "BobberRigUserInputController", "idkphhcfgjo", 0, reinterpret_cast<uintptr_t>(&T_bobber_idkphhcfgjo) },
        { "RF4.Client.FishingScene", "BobberRigUserInputController", "ilodafeomao", 0, reinterpret_cast<uintptr_t>(&T_bobber_ilodafeomao) },
        { "RF4.Client.FishingScene", "kcolbodghlk", "jdffjhednal", 2, reinterpret_cast<uintptr_t>(&T_kc_jdffjhednal) },
        { "RF4.Client.FishingScene", "kcolbodghlk", "glpmmafocnn", 2, reinterpret_cast<uintptr_t>(&T_kc_glpmmafocnn) },
        { "RF4.Client.FishingScene", "kcolbodghlk", "fmjlmmpimjd", 2, reinterpret_cast<uintptr_t>(&T_kc_fmjlmmpimjd) },
        { "RF4.Client.FishingScene", "kcolbodghlk", "imjpphjjpic", 2, reinterpret_cast<uintptr_t>(&T_kc_imjpphjjpic) },
        { "RF4.Client.FishingScene", "kcolbodghlk", "bnofjganehb", 2, reinterpret_cast<uintptr_t>(&T_kc_bnofjganehb) },
        { "RF4.Client.UI.HUD", "RHUDPlayerParamsWidget", "Update", 0, reinterpret_cast<uintptr_t>(&T_params_update) },
    };

    bool Il2SpyInstalled() { return s_spyAny; }

    // Отдельная установка хука виджета шкал (вызывается из F6)
    bool Il2StatsHookInstall() {
        SpySlot& s = s_spy[15];
        if (s.installed) return true;
        s.klass = Il2Cpp::FindClass("RF4.Client.UI.HUD", "RHUDPlayerParamsWidget");
        s.mi = Il2Cpp::FindMethodInfo("RF4.Client.UI.HUD", "RHUDPlayerParamsWidget", "Update", 0);
        if (s.klass == 0 || s.mi == 0) {
            Logger::Log("[stats] RHUDPlayerParamsWidget::Update not found in metadata");
            return false;
        }
        uintptr_t orig = 0;
        if (!Il2Cpp::InstallMethodSwapHook(s.klass, s.mi, kSpyDefs[15].fn, orig)) {
            Logger::Log("[stats] widget hook install failed");
            return false;
        }
        s.orig = orig;
        s.hookFn = kSpyDefs[15].fn;
        s.installed = true;
        s_spyAny = true;
        Logger::Log("[stats] widget hook installed (waiting for first Update...)");
        return true;
    }

    bool Il2SpyInstall() {
        if (s_spyAny) return true;
        int okCount = 0;

        // Диагностика: пробуем найти kcolbodghlk разными способами
        const char* kcNames[] = {
            "kcolbodghlk",
            "BobberRigUserInputController/kcolbodghlk",
            "BobberRigUserInputController+kcolbodghlk"
        };
        for (int i = 0; i < 3; ++i) {
            uintptr_t k = Il2Cpp::FindClass("RF4.Client.FishingScene", kcNames[i]);
            Logger::Log(std::string("[spy2] FindClass(\"RF4.Client.FishingScene\", \"") +
                kcNames[i] + "\") = " + (k ? Utils::ToHex(k) : "NOT FOUND"));
            if (!k) {
                k = Il2Cpp::FindClass("", kcNames[i]);
                Logger::Log(std::string("[spy2] FindClass(\"\", \"") +
                    kcNames[i] + "\") = " + (k ? Utils::ToHex(k) : "NOT FOUND"));
            }
        }

        for (int i = 0; i < 16; ++i) {
            SpySlot& s = s_spy[i];
            if (s.installed) { ++okCount; continue; }   // защита от повторной установки
            s.klass = Il2Cpp::FindClass(kSpyDefs[i].ns, kSpyDefs[i].cls);

            if (s.klass == 0 && std::strcmp(kSpyDefs[i].cls, "kcolbodghlk") == 0) {
                s.klass = Il2Cpp::FindClass("RF4.Client.FishingScene", "BobberRigUserInputController/kcolbodghlk");
                if (s.klass == 0)
                    s.klass = Il2Cpp::FindClass("RF4.Client.FishingScene", "BobberRigUserInputController+kcolbodghlk");
                if (s.klass == 0)
                    s.klass = Il2Cpp::FindClass("", "kcolbodghlk");
            }

            s.mi = Il2Cpp::FindMethodInfo(kSpyDefs[i].ns, kSpyDefs[i].cls, kSpyDefs[i].m, kSpyDefs[i].a);

            if (s.mi == 0 && std::strcmp(kSpyDefs[i].cls, "kcolbodghlk") == 0) {
                s.mi = Il2Cpp::FindMethodInfo("RF4.Client.FishingScene", "BobberRigUserInputController/kcolbodghlk", kSpyDefs[i].m, kSpyDefs[i].a);
                if (s.mi == 0)
                    s.mi = Il2Cpp::FindMethodInfo("RF4.Client.FishingScene", "BobberRigUserInputController+kcolbodghlk", kSpyDefs[i].m, kSpyDefs[i].a);
                if (s.mi == 0)
                    s.mi = Il2Cpp::FindMethodInfo("", "kcolbodghlk", kSpyDefs[i].m, kSpyDefs[i].a);
            }

            s.installed = false;
            if (s.klass == 0 || s.mi == 0) {
                Logger::Log(std::string("[spy2] target not found: ") + kSpyDefs[i].cls + "::" + kSpyDefs[i].m);
                continue;
            }
            uintptr_t orig = 0;
            if (!Il2Cpp::InstallMethodSwapHook(s.klass, s.mi, kSpyDefs[i].fn, orig)) {
                Logger::Log(std::string("[spy2] install failed: ") + kSpyDefs[i].cls + "::" + kSpyDefs[i].m);
                continue;
            }
            s.orig = orig;
            s.hookFn = kSpyDefs[i].fn;
            s.installed = true;
            ++okCount;
            Logger::Log(std::string("[spy2] hook installed: ") + kSpyDefs[i].cls + "::" + kSpyDefs[i].m);
        }
        s_spyAny = (okCount > 0);
        Logger::Log("[spy2] spy hooks installed: " + std::to_string(okCount) + "/16");
        return s_spyAny;
    }

    void Il2SpyRemove() {
        if (!s_spyAny) return;
        for (int i = 0; i < 16; ++i) {
            SpySlot& s = s_spy[i];
            if (!s.installed) continue;
            Il2Cpp::RemoveMethodSwapHook(s.klass, s.mi, s.hookFn, s.orig);
            s.installed = false;
        }
        s_spyAny = false;
        g_statsWidget = 0;
        Logger::Log("[spy2] spy hooks removed");
    }

    // ================= КАЛИБРОВОЧНЫЙ СКАН =================
    struct HardCoded {
        unsigned long rva;
        ParamType pt;
        uintptr_t self;
        const char* name;
    };

    static const HardCoded kCandidates[] = {
        { 0x10cf5a0, PT_NONE,     SELF_CONTROLLER, "UIC::ilodafeomao()" },
        { 0x10cf640, PT_NONE,     SELF_CONTROLLER, "UIC::idkphhcfgjo()" },
        { 0x10cf750, PT_BOOLKEY,  SELF_CONTROLLER, "UIC::memkiiiciji(bool,key)" },
        { 0x10cfa00, PT_BOOLKEY,  SELF_CONTROLLER, "UIC::nohhnpacafb(bool,key)" },
        { 0x10cf480, PT_NONE,     SELF_CONTROLLER, "UIC::kncfdcigbkh()" },
        { 0x5dd5b0, PT_BOOL, 0, "fpoinnbelbp(bool)" },
        { 0x5da660, PT_BOOL, 0, "ienafjhliep(bool)" },
        { 0x5d8d90, PT_BOOL, 0, "ickmdjbjijj(bool)" },
        { 0x5df990, PT_BOOL, 0, "mnaffajkhil(bool)" },
        { 0x5df9a0, PT_BOOL, 0, "jdeeddhgamn(bool)" },
        { 0x5df280, PT_BOOL, 0, "dpcflmmaahj(bool)" },
        { 0x5e0bb0, PT_BOOL, 0, "pbabfohjmen(bool)" },
        { 0x5e2350, PT_BOOL, 0, "haobbiebomg(bool)" },
        { 0x5d9f20, PT_BOOL, 0, "pljdhmejagc(bool)" },
        { 0x5dc340, PT_BOOL, 0, "leapgippjnd(bool)" },
        { 0x5dd550, PT_BOOL, 0, "llkmfpehpdm(bool)" },
        { 0x5e0130, PT_BOOL, 0, "aiimliemkpm(bool)" },
        { 0x5d7540, PT_NONE, 0, "fahjefngfjj" },
        { 0x5d7590, PT_NONE, 0, "bljigloclcd" },
        { 0x5d75b0, PT_NONE, 0, "achhgcjhifk" },
        { 0x5d75c0, PT_NONE, 0, "hgbmclfaejg" },
        { 0x5d9390, PT_NONE, 0, "hicfbmmddic" },
        { 0x5d9a50, PT_NONE, 0, "ilpjecifnjl" },
        { 0x5d9ad0, PT_NONE, 0, "ihlojgckimg" },
        { 0x5daa20, PT_NONE, 0, "kpkdedleggp" },
        { 0x5dc100, PT_NONE, 0, "jdnkghbopbn" },
        { 0x5dc300, PT_NONE, 0, "olifeoilikc" },
        { 0x5dc320, PT_NONE, 0, "cololfkihlk" },
        { 0x5de830, PT_NONE, 0, "gfklfhepjmf" },
        { 0x5dea60, PT_NONE, 0, "hiecfdnddna" },
        { 0x5debb0, PT_NONE, 0, "blddlljocoo" },
        { 0x5df8d0, PT_NONE, 0, "ioknoemochn" },
        { 0x5dfcf0, PT_NONE, 0, "bnadmcaekpn" },
        { 0x5dfdd0, PT_NONE, 0, "immblcbeakm" },
        { 0x5e0010, PT_NONE, 0, "mljiobbkhfg" },
        { 0x5e0430, PT_NONE, 0, "nheckfkhald" },
        { 0x5e0cd0, PT_NONE, 0, "igicenpgjam" },
    };

    void Il2HooksetScan() {
        g_il2Count = 0;
        g_il2ScanOk = false;
        g_il2BadMask = 0;
        g_il2CalIdx = 0;
        g_il2FoundIdx = -1;

        HMODULE ga = GetModuleHandleA("GameAssembly.dll");
        if (ga == nullptr) {
            Logger::Log("[il2hs] scan: GameAssembly.dll not found");
            return;
        }
        g_il2GaBase = reinterpret_cast<uintptr_t>(ga);

        int n = sizeof(kCandidates) / sizeof(kCandidates[0]);
        for (int i = 0; i < n && g_il2Count < 64; ++i) {
            Il2MethodSlot& s = g_il2Table[g_il2Count];
            s.ptr = g_il2GaBase + kCandidates[i].rva;
            s.paramType = kCandidates[i].pt;
            s.selfOverride = kCandidates[i].self;
            strncpy_s(s.name, sizeof(s.name), kCandidates[i].name, _TRUNCATE);
            ++g_il2Count;
        }

        g_il2ScanOk = (g_il2Count > 0);
        Logger::Log("[il2hs] scan: " + std::to_string(g_il2Count) +
            " candidates (5 input-chain UIC first, then FishingSet pool)");
        for (int i = 0; i < g_il2Count; ++i) {
            Logger::Log("[il2hs]   cand#" + std::to_string(i) + " " +
                std::string(g_il2Table[i].name) +
                " rva=" + Utils::ToHex(g_il2Table[i].ptr - g_il2GaBase) +
                (g_il2Table[i].selfOverride == SELF_CONTROLLER ? " self=UIC" : " self=rig"));
        }

        if (g_rigInstance != 0) {
            Il2ResolveController(g_rigInstance);
        }
    }
}