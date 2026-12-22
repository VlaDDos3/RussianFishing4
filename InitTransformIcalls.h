#pragma once
#include <Windows.h>

namespace RF4::Il2Cpp {
    // Нативный icall-путь: void fn(void* transform, float* out3)
    typedef void (*fn_TransformGetPosition)(void*, float*);
    extern fn_TransformGetPosition g_transformGetPosition;

    // Fallback-путь: sret-конвенция IL2CPP: void fn(float* out3, void* this, void* methodInfo)
    typedef void (*fn_GetPositionSret)(float*, void*, void*);
    extern fn_GetPositionSret g_getPositionSret;
    extern void* g_getPositionMethod;

    // Сначала пробует icall-имена, затем managed-транк Transform::get_position
    bool InitTransformIcalls();
}