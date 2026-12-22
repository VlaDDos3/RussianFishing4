#include "AttachIl2CppThread.h"
#include "Il2CppApi.h"
#include "Logger.h"

namespace RF4::Il2Cpp {
    void AttachIl2CppThread() {
        if (g_attachedThread != nullptr) return;
        if (g_domain_get == nullptr || g_thread_attach == nullptr) return;

        g_attachedThread = g_thread_attach(g_domain_get());
        Logger::Log(g_attachedThread != nullptr
            ? "[il2cpp] thread attached to IL2CPP GC"
            : "[il2cpp] thread attach FAILED");
    }
}