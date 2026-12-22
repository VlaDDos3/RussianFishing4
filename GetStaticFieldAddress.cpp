#include "GetStaticFieldAddress.h"
#include "FindClass.h"
#include "FindStaticFieldsBase.h"
#include "Il2CppApi.h"
#include "Logger.h"
#include "ToHex.h"
#include <string>

namespace RF4::Il2Cpp {
    uintptr_t GetStaticFieldAddress(const char* namespaze, const char* className,
        const char* fieldName, float knownValue) {

        if (g_class_get_fields == nullptr || g_field_get_name == nullptr ||
            g_field_get_flags == nullptr || g_field_get_offset == nullptr) {
            Logger::Log("[addr] field API not available");
            return 0;
        }

        uintptr_t klass = FindClass(namespaze, className);
        if (klass == 0) return 0;

        void* iter = nullptr;
        Il2CppFieldInfo* field = g_class_get_fields(reinterpret_cast<Il2CppClass*>(klass), &iter);

        while (field != nullptr) {
            const char* n = g_field_get_name(field);
            uint32_t flags = g_field_get_flags(field);
            bool isStatic = (flags & 0x10) != 0;

            if (isStatic && n != nullptr && std::string(n) == fieldName) {
                int32_t offset = g_field_get_offset(field);

                uintptr_t base = 0;
                if (!FindStaticFieldsBase(klass, offset, knownValue, base)) {
                    Logger::Log("[addr] cannot locate static_fields for " + std::string(className));
                    return 0;
                }

                uintptr_t addr = base + static_cast<uintptr_t>(static_cast<int64_t>(offset));
                Logger::Log("[addr] " + std::string(className) + "::" + fieldName +
                    " base=" + Utils::ToHex(base) +
                    " offset=" + Utils::ToHex(static_cast<unsigned long long>(static_cast<uint32_t>(offset))) +
                    " absolute=" + Utils::ToHex(addr));
                return addr;
            }

            field = g_class_get_fields(reinterpret_cast<Il2CppClass*>(klass), &iter);
        }

        Logger::Log("[addr] static field not found: " + std::string(className) + "::" + fieldName);
        return 0;
    }
}