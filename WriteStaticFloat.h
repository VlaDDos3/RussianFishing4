#pragma once

namespace RF4::Il2Cpp {
    // Пишет значение в static float поле класса.
    // Параметры const char*: безопасно для вызовов из SEH-функций (__try),
    // никаких временных объектов с деструкторами на месте вызова (C2712).
    bool WriteStaticFloat(const char* namespaze, const char* className,
        const char* fieldName, float value);
}