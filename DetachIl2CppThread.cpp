#include "DetachIl2CppThread.h"
#include "Il2CppApi.h"
#include "Logger.h"

namespace RF4::Il2Cpp {
    void DetachIl2CppThread() {
        if (g_attachedThread == nullptr || g_thread_detach == nullptr) return;

        g_thread_detach(g_attachedThread);
        g_attachedThread = nullptr;
        Logger::Log("[il2cpp] thread detached from IL2CPP GC");
    }
}