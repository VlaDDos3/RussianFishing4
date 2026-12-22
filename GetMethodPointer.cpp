#include "GetMethodPointer.h"
#include "FindClass.h"
#include "Il2CppApi.h"
#include "Logger.h"

namespace RF4::Il2Cpp {
    uintptr_t GetMethodPointer(const std::string& namespaze, const std::string& className,
        const std::string& methodName, int argCount) {

        uintptr_t klass = FindClass(namespaze, className);
        if (klass == 0 || g_class_get_method_from_name == nullptr) {
            return 0;
        }

        const Il2CppMethod* method = g_class_get_method_from_name(
            reinterpret_cast<Il2CppClass*>(klass),
            methodName.c_str(),
            argCount);

        if (method == nullptr) {
            Logger::Log("[il2cpp] method not found: " + className + "::" + methodName);
            return 0;
        }

        uintptr_t ptr = 0;
        if (g_method_get_pointer != nullptr) {
            // Штатный путь: экспорт есть
            ptr = reinterpret_cast<uintptr_t>(g_method_get_pointer(method));
        }
        else {
            // Fallback: первое поле MethodInfo (offset 0x0) = Il2CppMethodPointer methodPointer
            ptr = *reinterpret_cast<const uintptr_t*>(method);
        }

        // Один раз пишем, каким путём получили указатель
        static bool sourceLogged = false;
        if (!sourceLogged) {
            Logger::Log(g_method_get_pointer != nullptr
                ? "[il2cpp] method pointer source: export il2cpp_method_get_pointer"
                : "[il2cpp] method pointer source: MethodInfo->methodPointer (offset 0x0)");
            sourceLogged = true;
        }

        return ptr;
    }
}