#pragma once

namespace RF4::Cheats {
    // Наша замена RUIEquipmentTable::OnInvalidate(void* this).
    // Вызывается НА ГЛАВНОМ ПОТОКЕ ИГРЫ.
    void HookedOnInvalidate(void* self);
}