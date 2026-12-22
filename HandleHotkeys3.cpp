#include "HandleHotkeys3.h"
#include "HookState.h"
#include "FindClass.h"
#include "SehReadU64At.h"
#include "SendGameKey.h"
#include "Logger.h"
#include <Windows.h>
#include <cstdio>
#include <string>

namespace RF4::Cheats {

    // ===== RVA из дампа =====
    static const uintptr_t RVA_FIND_OBJECT_TYPE = 0x30636f0;  // Object.FindObjectOfType(Type)
    static const uintptr_t RVA_FISHMARKET_OPEN = 0x10e5360;   // FishMarket.iefblgmnhec()
    static const uintptr_t RVA_BUTTON_ONCLICK = 0xd59800;     // RUIButton.OnClick()

    // ===== типы функций =====
    typedef void* (*class_get_type_t)(void*);
    typedef const char* (*class_get_name_t)(void*);
    typedef void* (*object_get_class_t)(void*);
    typedef void* (*find_object_type_t)(void*);
    typedef void (*fishmarket_open_t)(void*);
    typedef void (*button_onclick_t)(void*);

    static class_get_type_t s_classGetType = nullptr;
    static class_get_name_t s_clsGetName = nullptr;
    static object_get_class_t s_objGetClass = nullptr;
    static find_object_type_t s_findObject = nullptr;
    static fishmarket_open_t s_fishMarketOpen = nullptr;
    static button_onclick_t s_buttonOnClick = nullptr;

    static uintptr_t s_gameAssemblyBase = 0;
    static uintptr_t s_fishMarketInstance = 0;

    static void EnsureAPIs() {
        if (s_gameAssemblyBase) return;
        HMODULE ga = GetModuleHandleA("GameAssembly.dll");
        if (!ga) return;
        s_gameAssemblyBase = reinterpret_cast<uintptr_t>(ga);

        s_classGetType = reinterpret_cast<class_get_type_t>(
            GetProcAddress(ga, "il2cpp_class_get_type"));
        s_clsGetName = reinterpret_cast<class_get_name_t>(
            GetProcAddress(ga, "il2cpp_class_get_name"));
        s_objGetClass = reinterpret_cast<object_get_class_t>(
            GetProcAddress(ga, "il2cpp_object_get_class"));
        s_findObject = reinterpret_cast<find_object_type_t>(
            s_gameAssemblyBase + RVA_FIND_OBJECT_TYPE);
        s_fishMarketOpen = reinterpret_cast<fishmarket_open_t>(
            s_gameAssemblyBase + RVA_FISHMARKET_OPEN);
        s_buttonOnClick = reinterpret_cast<button_onclick_t>(
            s_gameAssemblyBase + RVA_BUTTON_ONCLICK);

        char buf[256];
        sprintf_s(buf, sizeof(buf),
            "[autosell] APIs: GA=%llX getType=%d getName=%d getObjClass=%d findObj=%d fmOpen=%d btnClick=%d",
            static_cast<unsigned long long>(s_gameAssemblyBase),
            s_classGetType ? 1 : 0, s_clsGetName ? 1 : 0, s_objGetClass ? 1 : 0,
            s_findObject ? 1 : 0, s_fishMarketOpen ? 1 : 0, s_buttonOnClick ? 1 : 0);
        Logger::Log(buf);
    }

    // ===== сырые обёртки с SEH (без объектов с деструкторами) =====
    static void* ClassGetTypeRaw(void* cls) {
        __try { return s_classGetType(cls); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    }
    static const char* NameOfRaw(uintptr_t obj) {
        __try {
            void* cls = s_objGetClass(reinterpret_cast<void*>(obj));
            if (!cls) return nullptr;
            return s_clsGetName(cls);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    }
    static void* FindObjectRaw(void* typeObj) {
        __try { return s_findObject(typeObj); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    }
    static bool MarketOpenRaw(void* fm) {
        __try { s_fishMarketOpen(fm); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    static bool ButtonClickRaw(void* btn) {
        __try { s_buttonOnClick(btn); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    static std::string NameOf(uintptr_t obj) {
        if (!obj) return std::string();
        const char* n = NameOfRaw(obj);
        return n ? std::string(n) : std::string();
    }

    // ===== найти FishMarket в сцене =====
    static uintptr_t FindFishMarket() {
        if (s_fishMarketInstance) return s_fishMarketInstance;
        EnsureAPIs();
        if (!s_classGetType || !s_findObject || !s_objGetClass) return 0;

        void* cls = reinterpret_cast<void*>(
            Il2Cpp::FindClass("RF4.Client.FishingScene", "FishMarket"));
        if (!cls) {
            Logger::Log("[autosell] ERROR: FishMarket class not found");
            return 0;
        }
        void* typeObj = ClassGetTypeRaw(cls);
        if (!typeObj) {
            Logger::Log("[autosell] ERROR: class_get_type returned null");
            return 0;
        }
        void* found = FindObjectRaw(typeObj);
        if (!found) {
            Logger::Log("[autosell] FishMarket NOT in scene (ты не на локации с рынком?)");
            return 0;
        }
        s_fishMarketInstance = reinterpret_cast<uintptr_t>(found);
        char buf[192];
        sprintf_s(buf, sizeof(buf), "[autosell] FishMarket @ %llX",
            static_cast<unsigned long long>(s_fishMarketInstance));
        Logger::Log(buf);
        return s_fishMarketInstance;
    }

    // ===== открыть рынок =====
    static bool OpenMarket() {
        uintptr_t fm = FindFishMarket();
        if (!fm) return false;
        if (MarketOpenRaw(reinterpret_cast<void*>(fm))) {
            Logger::Log("[autosell] market open called OK");
            return true;
        }
        Logger::Log("[autosell] ERROR: exception in market open");
        return false;
    }

    // ===== список активных диалогов из UIController =====
    // UIController лежит в GameController+0x20, GameController — синглтон.
    // Синглтон GameController мы уже умеем брать через FindClass+statics (как в неломайке).
    static uintptr_t s_gameController = 0;
    static uintptr_t FindGameController() {
        if (s_gameController) return s_gameController;
        void* cls = reinterpret_cast<void*>(
            Il2Cpp::FindClass("RF4.Client", "GameController"));
        if (!cls) return 0;
        uintptr_t cb = reinterpret_cast<uintptr_t>(cls);
        static const uintptr_t offs[] = { 0xB8, 0xB0, 0xA8, 0xC0, 0xC8 };
        for (int i = 0; i < 5; ++i) {
            uintptr_t sf = 0;
            Il2Cpp::SehReadU64At(cb + offs[i], sf);
            if (!sf || sf < 0x10000 || sf > 0x7FFFFFFFFFFF) continue;
            uintptr_t inst = 0;
            Il2Cpp::SehReadU64At(sf, inst);
            if (!inst || inst < 0x10000 || inst > 0x7FFFFFFFFFFF) continue;
            s_gameController = inst;
            return s_gameController;
        }
        return 0;
    }

    static uintptr_t FindUIController() {
        uintptr_t gc = FindGameController();
        if (!gc) return 0;
        uintptr_t uic = 0;
        Il2Cpp::SehReadU64At(gc + 0x20, uic);
        return (uic && uic > 0x10000 && uic < 0x7FFFFFFFFFFF) ? uic : 0;
    }

    // ===== найти кнопки рынка через точечную цепочку =====
    struct MarketButtons {
        uintptr_t btnSelect = 0;
        uintptr_t btnSell = 0;
        uintptr_t tray = 0;
    };

    static bool ListGet(uintptr_t list, uintptr_t* arr, int* size) {
        uintptr_t a = 0, s = 0;
        Il2Cpp::SehReadU64At(list + 0x10, a);
        Il2Cpp::SehReadU64At(list + 0x18, s);
        *arr = a;
        *size = static_cast<int>(s & 0x7FFFFFFF);
        return a != 0 && *size > 0 && *size < 64;
    }

    static MarketButtons FindMarketButtons() {
        MarketButtons out;
        uintptr_t uic = FindUIController();
        if (!uic) return out;

        uintptr_t dlist = 0;
        Il2Cpp::SehReadU64At(uic + 0x70, dlist);
        if (!dlist) return out;
        uintptr_t darr = 0; int dsize = 0;
        if (!ListGet(dlist, &darr, &dsize)) return out;

        for (int i = 0; i < dsize; ++i) {
            uintptr_t dlg = 0;
            Il2Cpp::SehReadU64At(darr + 0x20 + static_cast<uintptr_t>(i) * 8, dlg);
            if (!dlg || dlg < 0x10000) continue;

            uintptr_t cont = 0;
            Il2Cpp::SehReadU64At(dlg + 0xC8, cont);
            if (!cont || cont < 0x10000) continue;
            uintptr_t plist = 0;
            Il2Cpp::SehReadU64At(cont + 0x78, plist);
            if (!plist || plist < 0x10000) continue;
            uintptr_t parr = 0; int psize = 0;
            if (!ListGet(plist, &parr, &psize)) continue;

            for (int p = 0; p < psize; ++p) {
                uintptr_t panel = 0;
                Il2Cpp::SehReadU64At(parr + 0x20 + static_cast<uintptr_t>(p) * 8, panel);
                if (!panel || panel < 0x10000) continue;
                std::string pn = NameOf(panel);
                if (pn.find("MarketExplorerPanel") == std::string::npos) continue;

                uintptr_t ctrl = 0;
                Il2Cpp::SehReadU64At(panel + 0x90, ctrl);
                if (!ctrl || ctrl < 0x10000) continue;
                uintptr_t tray = 0;
                Il2Cpp::SehReadU64At(ctrl + 0x90, tray);
                if (!tray || tray < 0x10000) continue;
                std::string tn = NameOf(tray);
                if (tn.find("Tray") == std::string::npos) continue;

                out.tray = tray;
                Il2Cpp::SehReadU64At(tray + 0xB0, out.btnSelect);
                Il2Cpp::SehReadU64At(tray + 0x98, out.btnSell);

                char buf[256];
                sprintf_s(buf, sizeof(buf),
                    "[autosell] BUTTONS: panel=%llX tray=%llX select=%llX sell=%llX",
                    static_cast<unsigned long long>(panel),
                    static_cast<unsigned long long>(tray),
                    static_cast<unsigned long long>(out.btnSelect),
                    static_cast<unsigned long long>(out.btnSell));
                Logger::Log(buf);
                return out;
            }
        }
        return out;
    }

    // ===== секвенсор продажи (без Sleep, по тикам) =====
    static int s_seq = 0;
    static unsigned long long s_seqT0 = 0;
    static int s_seqRetry = 0;

    static void SeqStart() {
        s_seq = 1;
        s_seqT0 = GetTickCount64();
        s_seqRetry = 0;
        Logger::Log("[autosell] SEQ: open market");
        OpenMarket();
    }

    static void SeqTick() {
        if (s_seq == 0) return;
        unsigned long long now = GetTickCount64();
        unsigned long long el = now - s_seqT0;

        switch (s_seq) {
        case 1: // ждём открытия диалога
            if (el >= 700) { s_seq = 2; s_seqT0 = now; }
            break;
        case 2: { // ищем кнопки, retry
            MarketButtons b = FindMarketButtons();
            if (b.btnSelect && b.btnSell) {
                Logger::Log("[autosell] SEQ: click SELECT-ALL");
                ButtonClickRaw(reinterpret_cast<void*>(b.btnSelect));
                s_seq = 3; s_seqT0 = now;
            }
            else if (++s_seqRetry > 8) {
                Logger::Log("[autosell] SEQ FAIL: buttons not found (рынок не открылся?)");
                Beep(300, 300);
                s_seq = 0;
            }
            else { s_seqT0 = now; }
            break;
        }
        case 3: // пауза после select
            if (el >= 300) {
                MarketButtons b = FindMarketButtons();
                if (b.btnSell) {
                    Logger::Log("[autosell] SEQ: click SELL");
                    ButtonClickRaw(reinterpret_cast<void*>(b.btnSell));
                }
                s_seq = 4; s_seqT0 = now;
            }
            break;
        case 4: // пауза после sell, потом Enter
            if (el >= 600) {
                SendGameKey(VK_RETURN);
                s_seq = 5; s_seqT0 = now;
            }
            break;
        case 5:
            if (el >= 300) {
                SendGameKey(VK_RETURN);
                s_seq = 6; s_seqT0 = now;
            }
            break;
        case 6:
            if (el >= 300) {
                SendGameKey(VK_ESCAPE); // закрыть рынок если остался открыт
                Logger::Log("[autosell] SEQ DONE: fish sold");
                Beep(1500, 120);
                s_seq = 0;
            }
            break;
        default:
            s_seq = 0;
            break;
        }
    }

    // ===== главный обработчик =====
    void HandleAutoSell() {
        EnsureAPIs();

        // F3 — просто открыть рынок
        bool d3 = (GetAsyncKeyState(VK_F3) & 0x8000) != 0;
        static bool p3 = false;
        if (d3 && !p3) {
            Logger::Log("[autosell] F3: open market");
            if (OpenMarket()) Beep(1200, 100); else Beep(300, 300);
        }
        p3 = d3;

        // F8 — полная автопродажа (открыть+выбрать+продать+закрыть)
        bool d8 = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
        static bool p8 = false;
        if (d8 && !p8 && s_seq == 0) {
            Logger::Log("[autosell] F8: full auto-sell sequence");
            SeqStart();
        }
        p8 = d8;

        SeqTick();
    }
}