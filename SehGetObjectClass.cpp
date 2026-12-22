#include "SehGetObjectClass.h"
#include "Il2CppApi.h"

namespace RF4::Il2Cpp {
    bool SehGetObjectClass(uintptr_t obj, uintptr_t& outKlass, uintptr_t& outNamePtr) {
        outKlass = 0;
        outNamePtr = 0;
        if (obj == 0 || g_object_get_class == nullptr || g_class_get_name == nullptr) return false;

        __try {
            void* klass = g_object_get_class(reinterpret_cast<void*>(obj));
            if (klass == nullptr) return false;

            const char* name = g_class_get_name(reinterpret_cast<Il2CppClass*>(klass));
            if (name == nullptr) return false;

            outKlass = reinterpret_cast<uintptr_t>(klass);
            outNamePtr = reinterpret_cast<uintptr_t>(name);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }
}