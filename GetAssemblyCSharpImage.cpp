#include "GetAssemblyCSharpImage.h"
#include "Il2CppApi.h"
#include "Logger.h"
#include "ToHex.h"
#include <cstring>
#include <string>

namespace RF4::Il2Cpp {
    uintptr_t GetAssemblyCSharpImage() {
        static uintptr_t cached = 0;
        if (cached != 0) return cached;

        if (!g_domain_get || !g_domain_get_assemblies || !g_assembly_get_image || !g_image_get_name) {
            return 0;
        }

        Il2CppDomain* domain = g_domain_get();
        if (domain == nullptr) {
            Logger::Log("[il2cpp] domain == null");
            return 0;
        }

        size_t count = 0;
        const Il2CppAssembly** assemblies = g_domain_get_assemblies(domain, &count);
        Logger::Log("[il2cpp] assemblies count: " + std::to_string(count));
        if (assemblies == nullptr) return 0;

        for (size_t i = 0; i < count; ++i) {
            Il2CppImage* image = g_assembly_get_image(assemblies[i]);
            if (image == nullptr) continue;

            const char* name = g_image_get_name(image);
            if (name != nullptr && std::strstr(name, "Assembly-CSharp") != nullptr) {
                cached = reinterpret_cast<uintptr_t>(image);
                Logger::Log("[il2cpp] Assembly-CSharp image: " + Utils::ToHex(cached) + " name=" + name);
                return cached;
            }
        }

        Logger::Log("[il2cpp] Assembly-CSharp image NOT FOUND");
        return 0;
    }
}