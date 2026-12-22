#pragma once

namespace RF4::Cheats {
    // Замена FisherFPS::Update(void* this) — джекпот: this игрока каждый кадр
    void HookedFisherFPSUpdate(void* self);
}