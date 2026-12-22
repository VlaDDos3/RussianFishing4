#include "FindMethodInfo.h"
#include "FindClass.h"
#include "Il2CppApi.h"
#include "Logger.h"
#include <string>

namespace RF4::Il2Cpp {
    uintptr_t FindMethodInfo(const char* namespaze, const char* className,
        const char* methodName, int argCount) {

        if (g_class_get_method_from_name == nullptr) return 0;

        uintptr_t klass = FindClass(namespaze, className);
        if (klass == 0) return 0;

        const Il2CppMethod* method = g_class_get_method_from_name(
            reinterpret_cast<Il2CppClass*>(klass), methodName, argCount);

        if (method == nullptr) {
            Logger::Log("[hook] MethodInfo not found: " + std::string(className) + "::" + methodName);
            return 0;
        }
        return reinterpret_cast<uintptr_t>(method);
    }
}