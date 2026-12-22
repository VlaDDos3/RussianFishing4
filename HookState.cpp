#include "HookState.h"

namespace RF4::Cheats {
    HookSlot g_slots[3] = {
        { "RUIEquipmentTable::OnInvalidate", 0, 0, 0, 0, false, 0 },
        { "FishingSet::Update", 0, 0, 0, 0, false, 0 },
        { "FisherFPSNew::Update/Late/Fixed", 0, 0, 0, 0, false, 0 },
    };
}