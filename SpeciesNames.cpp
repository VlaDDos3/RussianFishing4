#include "SpeciesNames.h"
#include <cstring>

namespace RF4::Cheats {
    const char* SpeciesDisplayName(const char* code) {
        if (code == nullptr) return nullptr;
        if (std::strcmp(code, "c.roach") == 0) return "плотва обыкновенная";
        if (std::strcmp(code, "e.chub") == 0) return "голавль";
        if (std::strcmp(code, "crucian") == 0) return "карась серебряный";
        if (std::strcmp(code, "c.carp") == 0) return "карась золотой (?)";
        if (std::strcmp(code, "a.sleeper") == 0) return "ротан";
        if (std::strcmp(code, "tench") == 0) return "линь";
        return nullptr;
    }
}