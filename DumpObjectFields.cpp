#include "DumpObjectFields.h"
#include "SehGetObjectClass.h"
#include "Il2CppApi.h"
#include "Logger.h"
#include "ToHex.h"
#include <string>

namespace RF4::Il2Cpp {
    void DumpObjectFields(uintptr_t obj, const char* tag, int maxFields) {
        uintptr_t klass = 0, namePtr = 0;
        if (!SehGetObjectClass(obj, klass, namePtr)) {
            Logger::Log(std::string("[dumpobj] ") + tag + ": cannot get class");
            return;
        }

        std::string cname = reinterpret_cast<const char*>(namePtr);
        Logger::Log("[dumpobj] " + std::string(tag) +
            " class=" + cname +
            " obj=" + Utils::ToHex(obj));

        if (g_class_get_fields == nullptr || g_field_get_name == nullptr ||
            g_field_get_flags == nullptr || g_field_get_offset == nullptr) {
            return;
        }

        void* iter = nullptr;
        Il2CppFieldInfo* f = g_class_get_fields(reinterpret_cast<Il2CppClass*>(klass), &iter);
        int count = 0;

        while (f != nullptr && count < maxFields) {
            const char* fn = g_field_get_name(f);
            uint32_t flags = g_field_get_flags(f);
            int32_t off = g_field_get_offset(f);
            bool isStatic = (flags & 0x10) != 0;

            Logger::Log(std::string("[dumpobj]   ") +
                (isStatic ? "static " : "inst   ") +
                (fn != nullptr ? fn : "?") +
                " offset=" + Utils::ToHex(static_cast<unsigned long long>(static_cast<uint32_t>(off))));

            ++count;
            f = g_class_get_fields(reinterpret_cast<Il2CppClass*>(klass), &iter);
        }
    }
}