#include "SafeTweakWrite.h"
#include "TweakState.h"
#include "ReadStaticFloat.h"
#include "DirectWriteStaticFloat.h"

namespace RF4::Cheats {
    bool SafeTweakWrite(float value, float expectedPre, float& readback,
        unsigned long& exceptionCode) {

        exceptionCode = 0;
        readback = -1.0f;

        if (!Il2Cpp::DirectWriteStaticFloat(TWEAK_NS, TWEAK_CLASS, TWEAK_FIELD,
            value, expectedPre, exceptionCode)) {
            return false;
        }

        // Readback для проверки
        Il2Cpp::ReadStaticFloat(TWEAK_NS, TWEAK_CLASS, TWEAK_FIELD, readback);
        return true;
    }
}