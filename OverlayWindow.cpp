#include "OverlayWindow.h"
#include "MenuState.h"
#include "CursorControl.h"
#include "GameInFocus.h"
#include <cstring>
#include <windowsx.h>
#include <string>

namespace RF4::Core {
    static HWND s_hwnd = nullptr;
    static int s_x = 0, s_y = 0, s_w = 420, s_h = 120;
    static char s_text[512] = "RF4 Cheater: starting...";
    static bool s_shown = false;
    static bool s_clickThrough = true;
    static bool s_dragging = false;
    static int s_dragDx = 0, s_dragDy = 0;
    static const wchar_t* CLASS_NAME = L"RF4CheaterOverlayClass";

    static constexpr int HEADER_H = 26;

    static void ApplySize() {
        int h = RF4::Cheats::g_menuOpen
            ? (RF4::Cheats::MENU_TOP + RF4::Cheats::MenuItemCount() * RF4::Cheats::LINE_H + 22)
            : 120;
        if (s_hwnd != nullptr && h != s_h) {
            s_h = h;
            SetWindowPos(s_hwnd, HWND_TOPMOST, 0, 0, s_w, s_h,
                SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOOWNERZORDER);
        }
    }

    static void ApplyClickThrough(bool through) {
        if (s_hwnd == nullptr || through == s_clickThrough) return;
        s_clickThrough = through;

        constexpr DWORD EX_BASE = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_NOACTIVATE;
        LONG_PTR ex = (LONG_PTR)(through ? (EX_BASE | WS_EX_TRANSPARENT) : EX_BASE);
        SetWindowLongPtrW(s_hwnd, GWL_EXSTYLE, ex);
        SetWindowPos(s_hwnd, HWND_TOPMOST, 0, 0, 0, 0,
            SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }

    static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
        switch (m) {
        case WM_LBUTTONDOWN: {
            int x = GET_X_LPARAM(l);
            int y = GET_Y_LPARAM(l);
            if (y < HEADER_H) {
                s_dragging = true;
                s_dragDx = x;
                s_dragDy = y;
                return 0;
            }
            if (RF4::Cheats::g_menuOpen) {
                RF4::Cheats::MenuClickAt(x, y, s_w, s_h);
            }
            return 0;
        }

        case WM_LBUTTONUP:
            s_dragging = false;
            return 0;

        case WM_MOUSEMOVE: {
            int x = GET_X_LPARAM(l);
            int y = GET_Y_LPARAM(l);
            if (s_dragging) {
                POINT cp = {};
                GetCursorPos(&cp);
                s_x = cp.x - s_dragDx;
                s_y = cp.y - s_dragDy;
                SetWindowPos(s_hwnd, nullptr, s_x, s_y, 0, 0,
                    SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            if (RF4::Cheats::g_menuOpen) {
                RF4::Cheats::MenuHoverAt(x, y, s_w, s_h);
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);

            RECT rc;
            GetClientRect(h, &rc);

            HBRUSH bg = CreateSolidBrush(RGB(14, 15, 17));
            FillRect(dc, &rc, bg);
            DeleteObject(bg);

            HFONT font = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
            HFONT oldFont = (HFONT)SelectObject(dc, font);
            SetBkMode(dc, TRANSPARENT);

            RECT hr = { 0, 0, rc.right, HEADER_H };
            HBRUSH hb = CreateSolidBrush(RGB(26, 28, 33));
            FillRect(dc, &hr, hb);
            DeleteObject(hb);

            SetTextColor(dc, RGB(150, 230, 140));
            RECT tt = { 8, 4, rc.right - 120, 24 };
            DrawTextA(dc, "RF4 CHEATER v0.17.3", -1, &tt, DT_LEFT | DT_TOP | DT_SINGLELINE);

            SetTextColor(dc, RGB(110, 110, 110));
            RECT th = { rc.right - 116, 4, rc.right - 6, 24 };
            DrawTextA(dc, "HOME/ESC close", -1, &th, DT_RIGHT | DT_TOP | DT_SINGLELINE);

            SetTextColor(dc, RGB(160, 165, 170));
            RECT tr = { 8, 30, rc.right - 8, RF4::Cheats::MENU_TOP - 8 };
            DrawTextA(dc, s_text, -1, &tr, DT_LEFT | DT_TOP | DT_WORDBREAK);

            if (RF4::Cheats::g_menuOpen) {
                HBRUSH sb = CreateSolidBrush(RGB(60, 64, 72));
                RECT sr = { 0, RF4::Cheats::MENU_TOP - 6, rc.right, RF4::Cheats::MENU_TOP - 4 };
                FillRect(dc, &sr, sb);
                DeleteObject(sb);

                int count = RF4::Cheats::MenuItemCount();
                for (int i = 0; i < count; ++i) {
                    RECT ir = { 0, RF4::Cheats::MENU_TOP + i * RF4::Cheats::LINE_H,
                        rc.right, RF4::Cheats::MENU_TOP + (i + 1) * RF4::Cheats::LINE_H - 2 };

                    bool sel = (i == RF4::Cheats::g_menuSelected);
                    if (sel) {
                        HBRUSH hl = CreateSolidBrush(RGB(34, 38, 45));
                        FillRect(dc, &ir, hl);
                        DeleteObject(hl);

                        RECT bar = { 0, ir.top, 3, ir.bottom };
                        HBRUSH ab = CreateSolidBrush(RGB(150, 230, 140));
                        FillRect(dc, &bar, ab);
                        DeleteObject(ab);
                    }

                    RECT lr = { 12, ir.top, rc.right - 110, ir.bottom };
                    SetTextColor(dc, sel ? RGB(235, 235, 235) : RGB(190, 192, 196));
                    DrawTextA(dc, RF4::Cheats::MenuItemLabel(i), -1, &lr,
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                    const char* st = RF4::Cheats::MenuItemStatus(i);
                    bool on = (std::strcmp(st, "off") != 0);
                    RECT str = { rc.right - 104, ir.top, rc.right - 10, ir.bottom };
                    SetTextColor(dc, on ? RGB(150, 230, 140) : RGB(120, 122, 126));
                    DrawTextA(dc, st, -1, &str, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                }

                RECT fr = { 8, rc.bottom - 18, rc.right - 8, rc.bottom - 4 };
                SetTextColor(dc, RGB(110, 112, 116));
                DrawTextA(dc, "drag header | LMB/arrows+Enter | ESC close", -1, &fr,
                    DT_LEFT | DT_TOP | DT_SINGLELINE);
            }

            HBRUSH fb = CreateSolidBrush(RGB(64, 68, 76));
            FrameRect(dc, &rc, fb);
            DeleteObject(fb);

            SelectObject(dc, oldFont);
            DeleteObject(font);
            EndPaint(h, &ps);
            return 0;
        }

        default:
            return DefWindowProcW(h, m, w, l);
        }
    }

    bool OverlayCreate() {
        if (s_hwnd != nullptr) return true;

        HINSTANCE hi = GetModuleHandleW(nullptr);

        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = WndProc;
        wc.hInstance = hi;
        wc.lpszClassName = CLASS_NAME;
        wc.hbrBackground = nullptr;
        if (!RegisterClassExW(&wc)) return false;

        s_x = GetSystemMetrics(SM_CXSCREEN) - 430;
        s_y = 10;

        s_hwnd = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_NOACTIVATE,
            CLASS_NAME, L"RF4 Cheater",
            WS_POPUP | WS_VISIBLE,
            s_x, s_y, s_w, s_h,
            nullptr, nullptr, hi, nullptr);

        if (s_hwnd == nullptr) return false;

        SetLayeredWindowAttributes(s_hwnd, 0, 240, LWA_ALPHA);
        return true;
    }

    void OverlayDestroy() {
        CursorUpdate(false);
        if (s_hwnd != nullptr) {
            DestroyWindow(s_hwnd);
            s_hwnd = nullptr;
        }
    }

    void OverlayPump() {
        if (s_hwnd == nullptr) return;

        CursorUpdate(RF4::Cheats::g_menuOpen);
        ApplySize();
        ApplyClickThrough(!RF4::Cheats::g_menuOpen);

        bool focus = RF4::Cheats::GameInFocus();
        if (focus != s_shown) {
            s_shown = focus;
            ShowWindow(s_hwnd, focus ? SW_SHOWNOACTIVATE : SW_HIDE);
        }

        MSG msg;
        while (PeekMessageW(&msg, s_hwnd, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    void OverlaySetText(const char* text) {
        strncpy_s(s_text, sizeof(s_text), text, _TRUNCATE);
        if (s_hwnd != nullptr) InvalidateRect(s_hwnd, nullptr, TRUE);
    }

    void OverlayGetRect(int& x, int& y, int& w, int& h) {
        x = s_x; y = s_y; w = s_w; h = s_h;
    }
}