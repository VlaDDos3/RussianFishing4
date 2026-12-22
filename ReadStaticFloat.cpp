#include "ReadStaticFloat.h"
#include "GetClassFields.h"
#include "Il2CppApi.h"
#include "Logger.h"
#include <string>

namespace RF4::Il2Cpp {
    bool ReadStaticFloat(const char* namespaze, const char* className,
        const char* fieldName, float& outValue) {

        outValue = 0.0f;

        if (g_field_static_get_value == nullptr) {
            Logger::Log("[fields] il2cpp_field_static_get_value not exported");
            return false;
        }

        // Конвертация const char* -> std::string происходит ЗДЕСЬ, вне любого __try
        std::vector<FieldEntry> fields = GetClassFields(namespaze, className);
        for (const FieldEntry& e : fields) {
            if (e.isStatic && e.name == fieldName) {
                g_field_static_get_value(reinterpret_cast<Il2CppFieldInfo*>(e.fieldInfo), &outValue);
                return true;
            }
        }

        Logger::Log(std::string("[fields] static field not found: ") + className + "::" + fieldName);
        return false;
    }
}