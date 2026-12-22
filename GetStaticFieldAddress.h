#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Возвращает реальный адрес static-поля в памяти процесса.
    // knownValue - значение, которое СЕЙЧАС должно лежать в поле
    // (используется для самокалибрующегося поиска static_fields).
    // Если поле не найдено - возвращает 0.
    uintptr_t GetStaticFieldAddress(const char* namespaze, const char* className,
        const char* fieldName, float knownValue);
}