#pragma once

namespace RF4::Cheats {
    extern bool g_menuOpen;
    extern int g_menuSelected;

    constexpr int MENU_TOP = 118;
    constexpr int LINE_H = 22;

    int MenuItemCount();
    const char* MenuItemLabel(int i);
    const char* MenuItemStatus(int i);
    void MenuMove(int dir);
    void MenuActivate(int idx = -1);
    void MenuToggle();
    // Наведение курсором: подсвечивает строку без активации
    void MenuHoverAt(int relX, int relY, int winW, int winH);
    // Клик: true = клик поглощён меню
    bool MenuClickAt(int relX, int relY, int winW, int winH);
}