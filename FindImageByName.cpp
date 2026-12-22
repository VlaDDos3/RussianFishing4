#include "FindImageByName.h"
#include "Il2CppApi.h"
#include "Logger.h"
#include <cstring>
#include <string>

namespace RF4::Il2Cpp {
    uintptr_t FindImageByName(const char* imageName) {
        if (g_domain_get == nullptr || g_domain_get_assemblies == nullptr ||
            g_assembly_get_image == nullptr || g_image_get_name == nullptr) {
            return 0;
        }

        Il2CppDomain* domain = g_domain_get();
        if (domain == nullptr) return 0;

        size_t count = 0;
        const Il2CppAssembly** assemblies = g_domain_get_assemblies(domain, &count);
        if (assemblies == nullptr) return 0;

        for (size_t i = 0; i < count; ++i) {
            Il2CppImage* image = g_assembly_get_image(assemblies[i]);
            if (image == nullptr) continue;

            const char* name = g_image_get_name(image);
            if (name != nullptr && std::strstr(name, imageName) != nullptr) {
                return reinterpret_cast<uintptr_t>(image);
            }
        }

        Logger::Log("[image] not found: " + std::string(imageName));
        return 0;
    }
}