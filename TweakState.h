#pragma once

namespace RF4::Cheats {
    // Цель твика v0.5 (косметика): RF4.Client.UI.RUITooltipProvider::bhalmkboafo = 0.05
    extern const char* TWEAK_NS;
    extern const char* TWEAK_CLASS;
    extern const char* TWEAK_FIELD;

    // v0.5.2: НЕ пишем точный ноль! 0.001 = визуально мгновенно,
    // но без деления на ноль / циклов с нулевым шагом в UI-коде игры
    constexpr float TWEAK_VALUE = 0.001f;

    extern bool g_tooltipTweakActive;
    extern float g_tooltipDelayOriginal;
    extern bool g_tooltipDelaySaved;
}