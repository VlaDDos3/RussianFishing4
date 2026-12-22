#include "VerifyDumpRva.h"
#include "GetMethodPointer.h"
#include "GetModuleBase.h"
#include "Logger.h"
#include "ToHex.h"
#include <string>

namespace RF4::Il2Cpp {
    void VerifyDumpRva() {
        uintptr_t ga = Modules::GetModuleBase(L"GameAssembly.dll");
        if (ga == 0) {
            Logger::Log("[verify] GameAssembly base unknown");
            return;
        }

        struct Check {
            const char* ns;
            const char* cls;
            const char* method;
            int args;
            unsigned long long expectedRva;
        };

        Check checks[2] = {
            { "RF4.VTULib.Boids", "FlocksSpawner", "Start", 0, 0x111fb10 },
            { "RF4.Client.Weather", "WeatherWindReceiver", "Start", 0, 0x12a8cf0 },
        };

        for (const Check& c : checks) {
            uintptr_t p = GetMethodPointer(c.ns, c.cls, c.method, c.args);
            if (p == 0) {
                Logger::Log(std::string("[verify] ") + c.cls + "::" + c.method + " NOT RESOLVED");
                continue;
            }

            uintptr_t rva = p - ga;
            Logger::Log(std::string("[verify] ") + c.cls + "::" + c.method +
                " runtime RVA=" + Utils::ToHex(rva) +
                " dump RVA=" + Utils::ToHex(c.expectedRva) +
                (rva == c.expectedRva ? " => MATCH" : " => MISMATCH!"));
        }
    }
}