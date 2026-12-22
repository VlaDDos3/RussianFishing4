#pragma once

namespace RF4::Il2Cpp {
    // Читает значение static float поля класса.
    // Параметры const char*: чтобы вызовы из SEH-функций (__try) не создавали
    // временных std::string с деструкторами (иначе ошибка C2712).
    bool ReadStaticFloat(const char* namespaze, const char* className,
        const char* fieldName, float& outValue);
}