#pragma once

namespace RF4::Cheats {
    // Замена FishingSet::Update(void* this) — активная снасть на главном потоке
    void HookedFishingSetUpdate(void* self);
}