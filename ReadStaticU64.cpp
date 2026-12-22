#include "ReadStaticU64.h"
#include "GetClassFields.h"
#include "Il2CppApi.h"
#include "Logger.h"

namespace RF4::Il2Cpp {
    bool ReadStaticU64(const std::string& namespaze, const std::string& className,
        const std::string& fieldName, uintptr_t& outValue) {

        outValue = 0;

        if (g_field_static_get_value == nullptr) {
            Logger::Log("[fields] il2cpp_field_static_get_value not exported");
            return false;
        }

        std::vector<FieldEntry> fields = GetClassFields(namespaze, className);
        for (const FieldEntry& e : fields) {
            if (e.isStatic && e.name == fieldName) {
                g_field_static_get_value(reinterpret_cast<Il2CppFieldInfo*>(e.fieldInfo), &outValue);
                return true;
            }
        }

        Logger::Log("[fields] static field not found: " + className + "::" + fieldName);
        return false;
    }
}