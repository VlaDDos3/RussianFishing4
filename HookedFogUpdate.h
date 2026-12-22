#pragma once

namespace RF4::Cheats {
    // Замена DynamicFogManager::Update(void* this)
    void HookedFogUpdate(void* self);
}