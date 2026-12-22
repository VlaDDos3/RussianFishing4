#include "GetModuleBase.h"

namespace RF4::Modules {
    uintptr_t GetModuleBase(const std::wstring& moduleName) {
        // Мы внутри процесса, поэтому достаточно GetModuleHandle
        HMODULE h = GetModuleHandleW(moduleName.c_str());
        return reinterpret_cast<uintptr_t>(h);
    }
}