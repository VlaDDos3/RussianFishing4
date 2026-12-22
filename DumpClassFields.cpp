#include "DumpClassFields.h"
#include "GetClassFields.h"
#include "Logger.h"
#include "ToHex.h"
#include <string>

namespace RF4::Il2Cpp {
    void DumpClassFields(const std::string& namespaze, const std::string& className) {
        std::vector<FieldEntry> fields = GetClassFields(namespaze, className);

        Logger::Log("[fields] dump " + namespaze + "." + className + ": " +
            std::to_string(fields.size()) + " fields");

        for (const FieldEntry& e : fields) {
            Logger::Log(std::string("[fields]   ") +
                (e.isStatic ? "static " : "inst   ") +
                e.name +
                " offset=" + Utils::ToHex((unsigned long long)(uint32_t)e.offset));
        }
    }
}