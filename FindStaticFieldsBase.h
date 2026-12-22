#pragma once
#include <Windows.h>
#include <cstdint>

namespace RF4::Il2Cpp {
    // Самокалибрующийся поиск указателя static_fields внутри Il2CppClass:
    // ищем слово-кандидат P такое, что *(float*)(P + fieldOffset) == knownValue.
    // Не зависит от версии Unity (никаких хардкодов смещений).
    bool FindStaticFieldsBase(uintptr_t klass, int32_t fieldOffset,
        float knownValue, uintptr_t& outBase);
}