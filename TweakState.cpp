#include "TweakState.h"

namespace RF4::Cheats {
    const char* TWEAK_NS = "RF4.Client.UI";
    const char* TWEAK_CLASS = "RUITooltipProvider";
    const char* TWEAK_FIELD = "bhalmkboafo";

    bool g_tooltipTweakActive = false;
    float g_tooltipDelayOriginal = 0.05f;
    bool g_tooltipDelaySaved = false;
}