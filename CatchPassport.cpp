#include "CatchPassport.h"
#include "SehReadFloatAt.h"
#include "Logger.h"
#include <map>
#include <string>

namespace RF4::Cheats {
    static std::map<std::string, int> s_seenCount;

    bool ProcessCatchPassport(const std::string& speciesCode, int grams, uintptr_t meta, int grade) {
        float f24 = 0.0f, f48 = 0.0f;
        if (meta != 0) {
            Il2Cpp::SehReadFloatAt(meta + 0x24, f24);
            Il2Cpp::SehReadFloatAt(meta + 0x48, f48);
        }

        Logger::Log("[passport] table: " + speciesCode +
            " grade=" + std::to_string(grade) +
            " weight=" + std::to_string(grams) + "g" +
            " f24=" + std::to_string(f24) +
            " f48=" + std::to_string(f48));

        bool red = false;

        if (grade != 1 && grade != 2) {
            red = true;
            Logger::Log("[passport] ANOMALY grade=" + std::to_string(grade) +
                " for " + speciesCode +
                "  <<< RED FLAG: trophy/rare? KEEP for study");
        }

        int& count = s_seenCount[speciesCode];
        count += 1;

        if (count == 1) {
            red = true;
            Logger::Log("[passport] NEW SPECIES for bot: " + speciesCode +
                " (first grade=" + std::to_string(grade) + ")" +
                "  <<< RED FLAG: unknown fish, default KEEP");
        }
        else {
            Logger::Log("[passport] known species " + speciesCode +
                " #" + std::to_string(count) + ", flags normal");
        }

        return red;
    }
}