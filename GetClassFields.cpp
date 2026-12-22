#include "GetClassFields.h"
#include "FindClass.h"
#include "Il2CppApi.h"
#include "Logger.h"

namespace RF4::Il2Cpp {
    std::vector<FieldEntry> GetClassFields(const std::string& namespaze, const std::string& className) {
        std::vector<FieldEntry> result;

        uintptr_t klass = FindClass(namespaze, className);
        if (klass == 0) return result;

        if (g_class_get_fields == nullptr || g_field_get_name == nullptr ||
            g_field_get_flags == nullptr || g_field_get_offset == nullptr) {
            Logger::Log("[fields] field API not available");
            return result;
        }

        void* iter = nullptr;
        Il2CppFieldInfo* field = g_class_get_fields(reinterpret_cast<Il2CppClass*>(klass), &iter);

        while (field != nullptr) {
            FieldEntry e;
            const char* n = g_field_get_name(field);
            e.name = (n != nullptr) ? n : "?";

            uint32_t flags = g_field_get_flags(field);
            e.isStatic = (flags & 0x10) != 0; // FIELD_ATTRIBUTE_STATIC

            e.offset = g_field_get_offset(field);
            e.fieldInfo = reinterpret_cast<uintptr_t>(field);

            result.push_back(e);

            field = g_class_get_fields(reinterpret_cast<Il2CppClass*>(klass), &iter);
        }

        return result;
    }
}