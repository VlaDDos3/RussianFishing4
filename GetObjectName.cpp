#include "GetObjectName.h"
#include "SehGetObjectClass.h"
#include "SehReadU64At.h"

namespace RF4::Il2Cpp {
    std::string GetObjectName(uintptr_t obj) {
        uintptr_t klass = 0, namePtr = 0;
        if (!SehGetObjectClass(obj, klass, namePtr)) return "<unknown>";

        // Страховка: строка имени должна читаться
        uintptr_t probe = 0;
        if (!SehReadU64At(namePtr, probe)) return "<badname>";

        return std::string(reinterpret_cast<const char*>(namePtr));
    }
}