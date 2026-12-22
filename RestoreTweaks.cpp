#include "RestoreTweaks.h"
#include "TweakState.h"
#include "SafeTweakWrite.h"
#include "Logger.h"
#include "ToHex.h"
#include <string>

namespace RF4::Cheats {
    void RestoreTweaks() {
        if (!g_tooltipTweakActive || !g_tooltipDelaySaved) return;

        unsigned long ex = 0;
        float rb = -1.0f;
        bool ok = SafeTweakWrite(g_tooltipDelayOriginal, TWEAK_VALUE, rb, ex);

        if (ok) {
            Logger::Log("[tweak] auto-restore: " + std::string(TWEAK_CLASS) + "::" + TWEAK_FIELD +
                " written back = " + std::to_string(g_tooltipDelayOriginal) +
                " readback=" + std::to_string(rb));
        }
        else {
            Logger::Log("[tweak] auto-restore FAILED, exception code=" + Utils::ToHex(ex));
        }

        g_tooltipTweakActive = false;
        g_tooltipDelaySaved = false;
    }
}