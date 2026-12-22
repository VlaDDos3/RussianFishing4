#pragma once

namespace RF4::Cheats {
    // Пишет значение в цель твика под полной защитой:
    // pre-read fuse + SEH-клетка + readback.
    bool SafeTweakWrite(float value, float expectedPre, float& readback,
        unsigned long& exceptionCode);
}