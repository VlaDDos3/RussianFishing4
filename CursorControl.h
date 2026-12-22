#pragma once

namespace RF4::Core {
    // Держит курсор видимым, пока открыто меню; гасит при закрытии.
    // Вызывать каждый тик насоса; баланс ShowCursor учитывается.
    void CursorUpdate(bool menuOpen);
}