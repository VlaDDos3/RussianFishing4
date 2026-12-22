#include "FindClass.h"
#include "GetAssemblyCSharpImage.h"
#include "Il2CppApi.h"
#include "Logger.h"

namespace RF4::Il2Cpp {
    uintptr_t FindClass(const std::string& namespaze, const std::string& className) {
        uintptr_t image = GetAssemblyCSharpImage();
        if (image == 0 || g_class_from_name == nullptr) return 0;

        uintptr_t klass = reinterpret_cast<uintptr_t>(
            g_class_from_name(
                reinterpret_cast<const Il2CppImage*>(image),
                namespaze.c_str(),
                className.c_str()));

        if (klass == 0) {
            Logger::Log("[il2cpp] class not found: " + namespaze + "." + className);
        }
        return klass;
    }
}