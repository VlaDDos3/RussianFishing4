#pragma once

namespace RF4::Il2Cpp {
    // Открепляет наш поток от IL2CPP/GC (вызывать перед выходом потока!)
    void DetachIl2CppThread();
}