#include "GameInputHook.h"
#include "MenuState.h"
#include "AutoReleaseState.h"
#include "Logger.h"
#include "ToHex.h"
#include <Windows.h>
#include <cstring>
#include <string>

namespace RF4::Core {
    static HWND s_gameHwnd = nullptr;
    static WNDPROC s_origProc = nullptr;

    static const ULONG_PTR SYNTH_TAG = 0x52463443; // "RF4C"

    // MouseSpy: состояние физических кнопок
    static bool s_physLmb = false;
    static unsigned long long s_lmbDownMs = 0;
    static bool s_physRmb = false;
    static unsigned long long s_rmbDownMs = 0;

    static std::string SinceBite(unsigned long long nowMs) {
        if (RF4::Cheats::g_biteDetectMs == 0) return "tSinceBite=no-bite";
        return "tSinceBite=" + std::to_string(static_cast<unsigned long>(nowMs - RF4::Cheats::g_biteDetectMs)) + "ms";
    }

    static BOOL CALLBACK EnumProc(HWND h, LPARAM) {
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        if (pid != GetCurrentProcessId()) return TRUE;

        wchar_t cls[96] = {};
        if (GetClassNameW(h, cls, 96) == 0) return TRUE;
        if (std::wcscmp(cls, L"RF4CheaterOverlayClass") == 0) return TRUE;
        if (!IsWindowVisible(h)) return TRUE;
        if (GetWindow(h, GW_OWNER) != nullptr) return TRUE;

        if (std::wcscmp(cls, L"UnityWndClass") == 0) {
            s_gameHwnd = h;
            return FALSE;
        }
        if (s_gameHwnd == nullptr) s_gameHwnd = h;
        return TRUE;
    }

    static LRESULT CALLBACK HookProc(HWND h, UINT m, WPARAM w, LPARAM l) {
        // ===== MouseSpy: только ФИЗИЧЕСКИЕ нажатия (синтетика помечена тегом) =====
        if (m == WM_LBUTTONDOWN || m == WM_LBUTTONUP ||
            m == WM_RBUTTONDOWN || m == WM_RBUTTONUP) {
            LPARAM extra = GetMessageExtraInfo();
            if (extra != (LPARAM)SYNTH_TAG) {
                unsigned long long now = GetTickCount64();
                int phase = RF4::Cheats::g_phasePublic;

                if (m == WM_LBUTTONDOWN) {
                    s_physLmb = true;
                    s_lmbDownMs = now;
                    Logger::Log("[spy] PHYS LMB DOWN " + SinceBite(now) + " phase=" + std::to_string(phase));
                }
                else if (m == WM_LBUTTONUP && s_physLmb) {
                    s_physLmb = false;
                    Logger::Log("[spy] PHYS LMB UP held=" +
                        std::to_string(static_cast<unsigned long>(now - s_lmbDownMs)) + "ms " +
                        SinceBite(now) + " phase=" + std::to_string(phase));
                }
                else if (m == WM_RBUTTONDOWN) {
                    s_physRmb = true;
                    s_rmbDownMs = now;
                    Logger::Log("[spy] PHYS RMB DOWN " + SinceBite(now) + " phase=" + std::to_string(phase));
                }
                else if (m == WM_RBUTTONUP && s_physRmb) {
                    s_physRmb = false;
                    Logger::Log("[spy] PHYS RMB UP held=" +
                        std::to_string(static_cast<unsigned long>(now - s_rmbDownMs)) + "ms " +
                        SinceBite(now) + " phase=" + std::to_string(phase));
                }
            }
        }

        // HOME - тумблер меню
        if (m == WM_KEYDOWN && w == VK_HOME) {
            RF4::Cheats::MenuToggle();
            return 0;
        }

        // Пока меню открыто и бот не держит рыбу - игра не получает ввод
        if (RF4::Cheats::g_menuOpen && !RF4::Cheats::g_mouseHolding) {
            switch (m) {
            case WM_KEYDOWN:
                if (w == VK_UP) { RF4::Cheats::MenuMove(-1); return 0; }
                if (w == VK_DOWN) { RF4::Cheats::MenuMove(1); return 0; }
                if (w == VK_RETURN || w == VK_LEFT || w == VK_RIGHT) { RF4::Cheats::MenuActivate(); return 0; }
                if (w == VK_ESCAPE) { RF4::Cheats::MenuToggle(); return 0; }
                return 0;
            case WM_CHAR:
            case WM_SYSKEYDOWN:
            case WM_SYSCHAR:
                return 0;
            case WM_LBUTTONDOWN:
            case WM_LBUTTONUP:
            case WM_RBUTTONDOWN:
            case WM_RBUTTONUP:
            case WM_MBUTTONDOWN:
            case WM_MBUTTONUP:
            case WM_MOUSEMOVE:
            case WM_MOUSEWHEEL:
                if (m == WM_LBUTTONDOWN) {
                    RF4::Cheats::MenuToggle();
                }
                return 0;
            default:
                break;
            }
        }

        return CallWindowProcW(s_origProc, h, m, w, l);
    }

    bool InstallGameInputHook() {
        if (s_origProc != nullptr) return true;

        s_gameHwnd = nullptr;
        EnumWindows(EnumProc, 0);
        if (s_gameHwnd == nullptr) {
            Logger::Log("[input] game window NOT FOUND - menu input hook skipped");
            return false;
        }

        wchar_t cls[96] = {};
        GetClassNameW(s_gameHwnd, cls, 96);
        char narrow[128] = {};
        for (int i = 0; i < 96 && cls[i] != 0; ++i) {
            narrow[i] = static_cast<char>(cls[i]);
        }

        Logger::Log("[input] game window hwnd=" + Utils::ToHex(reinterpret_cast<uintptr_t>(s_gameHwnd)) +
            " class=" + std::string(narrow));

        s_origProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(s_gameHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(HookProc)));
        if (s_origProc == nullptr) {
            Logger::Log("[input] SetWindowLongPtr failed - menu input hook skipped");
            s_gameHwnd = nullptr;
            return false;
        }

        Logger::Log("[input] game WndProc subclassed OK: HOME menu + MouseSpy (PHYS lines) active");
        return true;
    }

    void UninstallGameInputHook() {
        if (s_gameHwnd != nullptr && s_origProc != nullptr) {
            SetWindowLongPtrW(s_gameHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(s_origProc));
            s_origProc = nullptr;
            s_gameHwnd = nullptr;
            Logger::Log("[input] game WndProc restored");
        }
    }

    HWND GameInputGetHwnd() {
        return s_gameHwnd;
    }
}