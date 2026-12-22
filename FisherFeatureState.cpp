#include "FisherFeatureState.h"

namespace RF4::Cheats {
    uintptr_t g_fisherInstance = 0;
    bool g_fisherOriginsSaved = false;
    float g_origWalk = 0.0f;
    float g_origRun = 0.0f;
    float g_origBoots = 0.0f;
    float g_origWaders = 0.0f;
    bool g_speedHackOn = false;
    bool g_depthHackOn = false;   // TODO: кандидат на удаление
    bool g_restorePending = false;
    int g_speedMultIdx = 1;       // по умолчанию x2
    float g_speedMult = 2.0f;
    bool g_telemetryOn = false;
}