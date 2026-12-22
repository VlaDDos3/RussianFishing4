#pragma once
#include <Windows.h>
#include <cstdint>

namespace RF4::Il2Cpp {

    using Il2CppDomain = void;
    using Il2CppAssembly = void;
    using Il2CppImage = void;
    using Il2CppClass = void;
    using Il2CppMethod = void;
    using Il2CppThread = void;
    using Il2CppFieldInfo = void;
    using Il2CppObject = void;
    using Il2CppMethodPointer = void*;

    typedef Il2CppDomain* (*fn_il2cpp_domain_get)();
    typedef const Il2CppAssembly** (*fn_il2cpp_domain_get_assemblies)(const Il2CppDomain*, size_t*);
    typedef Il2CppImage* (*fn_il2cpp_assembly_get_image)(const Il2CppAssembly*);
    typedef const char* (*fn_il2cpp_image_get_name)(const Il2CppImage*);
    typedef Il2CppClass* (*fn_il2cpp_class_from_name)(const Il2CppImage*, const char*, const char*);
    typedef const Il2CppMethod* (*fn_il2cpp_class_get_method_from_name)(Il2CppClass*, const char*, int);
    typedef Il2CppMethodPointer(*fn_il2cpp_method_get_pointer)(const Il2CppMethod*);
    typedef Il2CppThread* (*fn_il2cpp_thread_attach)(Il2CppDomain*);
    typedef void (*fn_il2cpp_thread_detach)(Il2CppThread*);

    typedef Il2CppFieldInfo* (*fn_il2cpp_class_get_fields)(Il2CppClass*, void**);
    typedef const char* (*fn_il2cpp_field_get_name)(Il2CppFieldInfo*);
    typedef uint32_t(*fn_il2cpp_field_get_flags)(Il2CppFieldInfo*);
    typedef int32_t(*fn_il2cpp_field_get_offset)(Il2CppFieldInfo*);
    typedef void (*fn_il2cpp_field_static_get_value)(Il2CppFieldInfo*, void*);
    typedef void (*fn_il2cpp_field_static_set_value)(Il2CppFieldInfo*, void*);

    typedef Il2CppMethodPointer(*fn_il2cpp_resolve_icall)(const char*);

    // v0.10: методы и имена объектов
    typedef const Il2CppMethod* (*fn_il2cpp_class_get_methods)(Il2CppClass*, void**);
    typedef const char* (*fn_il2cpp_method_get_name)(const Il2CppMethod*);
    typedef Il2CppClass* (*fn_il2cpp_object_get_class)(Il2CppObject*);
    typedef const char* (*fn_il2cpp_class_get_name)(Il2CppClass*);

    extern fn_il2cpp_domain_get g_domain_get;
    extern fn_il2cpp_domain_get_assemblies g_domain_get_assemblies;
    extern fn_il2cpp_assembly_get_image g_assembly_get_image;
    extern fn_il2cpp_image_get_name g_image_get_name;
    extern fn_il2cpp_class_from_name g_class_from_name;
    extern fn_il2cpp_class_get_method_from_name g_class_get_method_from_name;
    extern fn_il2cpp_method_get_pointer g_method_get_pointer;
    extern fn_il2cpp_thread_attach g_thread_attach;
    extern fn_il2cpp_thread_detach g_thread_detach;

    extern fn_il2cpp_class_get_fields g_class_get_fields;
    extern fn_il2cpp_field_get_name g_field_get_name;
    extern fn_il2cpp_field_get_flags g_field_get_flags;
    extern fn_il2cpp_field_get_offset g_field_get_offset;
    extern fn_il2cpp_field_static_get_value g_field_static_get_value;
    extern fn_il2cpp_field_static_set_value g_field_static_set_value;

    extern fn_il2cpp_resolve_icall g_resolve_icall;

    extern fn_il2cpp_class_get_methods g_class_get_methods;
    extern fn_il2cpp_method_get_name g_method_get_name;
    extern fn_il2cpp_object_get_class g_object_get_class;
    extern fn_il2cpp_class_get_name g_class_get_name;

    extern Il2CppThread* g_attachedThread;

    bool InitIl2CppApi();
}