#pragma once
#include <Windows.h>

namespace RF4::Cheats {
    struct HookSlot {
        const char* label;
        uintptr_t klass;
        uintptr_t methodInfo;
        uintptr_t original;
        uintptr_t hookFn;
        bool installed;
        long fireCount;
    };

    // slot 0 = RUIEquipmentTable::OnInvalidate (контроль)
    // slot 1 = DynamicFogManager::Update (messaging-путь)
    // slot 2 = FisherFPS::Update (джекпот: this игрока каждый кадр)
    extern HookSlot g_slots[3];
}