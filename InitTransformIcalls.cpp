#include "InitTransformIcalls.h"
#include "Il2CppApi.h"
#include "FindImageByName.h"
#include "Logger.h"
#include <string>

namespace RF4::Il2Cpp {
    fn_TransformGetPosition g_transformGetPosition = nullptr;
    fn_GetPositionSret g_getPositionSret = nullptr;
    void* g_getPositionMethod = nullptr;

    bool InitTransformIcalls() {
        // Путь 1: icall по имени (быстро, если имя совпадёт)
        if (g_resolve_icall != nullptr) {
            static const char* CANDIDATES[] = {
                "UnityEngine.Transform::GetPosition_Injected()",
                "UnityEngine.Transform::get_position()",
                "UnityEngine.Transform::GetPosition()",
            };

            for (const char* name : CANDIDATES) {
                void* p = reinterpret_cast<void*>(g_resolve_icall(name));
                if (p != nullptr) {
                    g_transformGetPosition = reinterpret_cast<fn_TransformGetPosition>(p);
                    Logger::Log(std::string("[icall] resolved: ") + name);
                    return true;
                }
            }
            Logger::Log("[icall] all icall names missed, trying managed thunk fallback");
        }

        // Путь 2: managed-метод Transform::get_position() из UnityEngine.CoreModule.
        // Его methodPointer лежит в MethodInfo+0x0 (приём доказан в v0.3).
        uintptr_t image = FindImageByName("UnityEngine.CoreModule");
        if (image == 0) return false;

        uintptr_t klass = 0;
        if (g_class_from_name != nullptr) {
            klass = reinterpret_cast<uintptr_t>(
                g_class_from_name(reinterpret_cast<const Il2CppImage*>(image), "UnityEngine", "Transform"));
        }
        if (klass == 0) {
            Logger::Log("[icall] Transform class not found in CoreModule");
            return false;
        }

        const Il2CppMethod* m = nullptr;
        if (g_class_get_method_from_name != nullptr) {
            m = g_class_get_method_from_name(reinterpret_cast<Il2CppClass*>(klass), "get_position", 0);
        }
        if (m == nullptr) {
            Logger::Log("[icall] Transform::get_position MethodInfo not found");
            return false;
        }

        uintptr_t ptr = *reinterpret_cast<const uintptr_t*>(m);
        if (ptr == 0) {
            Logger::Log("[icall] get_position methodPointer is null");
            return false;
        }

        g_getPositionSret = reinterpret_cast<fn_GetPositionSret>(ptr);
        g_getPositionMethod = reinterpret_cast<void*>(const_cast<Il2CppMethod*>(m));
        Logger::Log("[icall] fallback thunk: Transform::get_position via MethodInfo+0x0");
        return true;
    }
}