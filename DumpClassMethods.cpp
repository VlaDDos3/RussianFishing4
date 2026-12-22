#include "DumpClassMethods.h"
#include "FindClass.h"
#include "Il2CppApi.h"
#include "Logger.h"
#include <string>

namespace RF4::Il2Cpp {
    void DumpClassMethods(const char* namespaze, const char* className) {
        if (g_class_get_methods == nullptr || g_method_get_name == nullptr) {
            Logger::Log("[methods] method iterator API not available");
            return;
        }

        uintptr_t klass = FindClass(namespaze, className);
        if (klass == 0) {
            Logger::Log("[methods] class not found: " + std::string(className));
            return;
        }

        Logger::Log("[methods] dump " + std::string(namespaze) + "." + className + ":");

        void* iter = nullptr;
        const Il2CppMethod* m = g_class_get_methods(reinterpret_cast<Il2CppClass*>(klass), &iter);
        int count = 0;

        while (m != nullptr && count < 80) {
            const char* n = g_method_get_name(m);
            Logger::Log(std::string("[methods]   ") + (n != nullptr ? n : "?"));
            ++count;
            m = g_class_get_methods(reinterpret_cast<Il2CppClass*>(klass), &iter);
        }
    }
}