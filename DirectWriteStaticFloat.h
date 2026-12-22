#pragma once

namespace RF4::Il2Cpp {
    // Резолвит адрес static-поля и пишет float через SEH-клетку с pre-read проверкой.
    // expectedPre - значение, которое ДОЛЖНО сейчас лежать в памяти (иначе запись абортится).
    bool DirectWriteStaticFloat(const char* namespaze, const char* className,
        const char* fieldName, float value, float expectedPre,
        unsigned long& outExceptionCode);
}