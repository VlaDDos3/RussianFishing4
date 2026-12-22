#include "GetTransformPosition.h"
#include "InitTransformIcalls.h"

namespace RF4::Il2Cpp {
    bool GetTransformPosition(uintptr_t transform, float& x, float& y, float& z,
        unsigned long& outExceptionCode) {

        x = 0.0f; y = 0.0f; z = 0.0f;
        outExceptionCode = 0;
        if (transform == 0) return false;

        float out0 = 0.0f, out1 = 0.0f, out2 = 0.0f;
        bool ok = false;

        __try {
            float buf[3] = { 0.0f, 0.0f, 0.0f };

            if (g_transformGetPosition != nullptr) {
                g_transformGetPosition(reinterpret_cast<void*>(transform), buf);
                ok = true;
            }
            else if (g_getPositionSret != nullptr) {
                g_getPositionSret(buf, reinterpret_cast<void*>(transform), g_getPositionMethod);
                ok = true;
            }

            out0 = buf[0];
            out1 = buf[1];
            out2 = buf[2];
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            outExceptionCode = GetExceptionCode();
            ok = false;
        }

        x = out0;
        y = out1;
        z = out2;
        return ok;
    }
}