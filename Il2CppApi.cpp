#include "Il2CppApi.h"
#include "Logger.h"
#include <string>

namespace RF4::Il2Cpp {

    fn_il2cpp_domain_get g_domain_get = nullptr;
    fn_il2cpp_domain_get_assemblies g_domain_get_assemblies = nullptr;
    fn_il2cpp_assembly_get_image g_assembly_get_image = nullptr;
    fn_il2cpp_image_get_name g_image_get_name = nullptr;
    fn_il2cpp_class_from_name g_class_from_name = nullptr;
    fn_il2cpp_class_get_method_from_name g_class_get_method_from_name = nullptr;
    fn_il2cpp_method_get_pointer g_method_get_pointer = nullptr;
    fn_il2cpp_thread_attach g_thread_attach = nullptr;
    fn_il2cpp_thread_detach g_thread_detach = nullptr;

    fn_il2cpp_class_get_fields g_class_get_fields = nullptr;
    fn_il2cpp_field_get_name g_field_get_name = nullptr;
    fn_il2cpp_field_get_flags g_field_get_flags = nullptr;
    fn_il2cpp_field_get_offset g_field_get_offset = nullptr;
    fn_il2cpp_field_static_get_value g_field_static_get_value = nullptr;
    fn_il2cpp_field_static_set_value g_field_static_set_value = nullptr;

    fn_il2cpp_resolve_icall g_resolve_icall = nullptr;

    fn_il2cpp_class_get_methods g_class_get_methods = nullptr;
    fn_il2cpp_method_get_name g_method_get_name = nullptr;
    fn_il2cpp_object_get_class g_object_get_class = nullptr;
    fn_il2cpp_class_get_name g_class_get_name = nullptr;

    Il2CppThread* g_attachedThread = nullptr;

    bool InitIl2CppApi() {
        HMODULE h = GetModuleHandleW(L"GameAssembly.dll");
        if (h == nullptr) {
            Logger::Log("[il2cpp] GameAssembly.dll not loaded");
            return false;
        }

        g_domain_get = (fn_il2cpp_domain_get)GetProcAddress(h, "il2cpp_domain_get");
        Logger::Log(std::string("[il2cpp] il2cpp_domain_get: ") + (g_domain_get ? "OK" : "FAIL"));

        g_domain_get_assemblies = (fn_il2cpp_domain_get_assemblies)GetProcAddress(h, "il2cpp_domain_get_assemblies");
        Logger::Log(std::string("[il2cpp] il2cpp_domain_get_assemblies: ") + (g_domain_get_assemblies ? "OK" : "FAIL"));

        g_assembly_get_image = (fn_il2cpp_assembly_get_image)GetProcAddress(h, "il2cpp_assembly_get_image");
        Logger::Log(std::string("[il2cpp] il2cpp_assembly_get_image: ") + (g_assembly_get_image ? "OK" : "FAIL"));

        g_image_get_name = (fn_il2cpp_image_get_name)GetProcAddress(h, "il2cpp_image_get_name");
        Logger::Log(std::string("[il2cpp] il2cpp_image_get_name: ") + (g_image_get_name ? "OK" : "FAIL"));

        g_class_from_name = (fn_il2cpp_class_from_name)GetProcAddress(h, "il2cpp_class_from_name");
        Logger::Log(std::string("[il2cpp] il2cpp_class_from_name: ") + (g_class_from_name ? "OK" : "FAIL"));

        g_class_get_method_from_name = (fn_il2cpp_class_get_method_from_name)GetProcAddress(h, "il2cpp_class_get_method_from_name");
        Logger::Log(std::string("[il2cpp] il2cpp_class_get_method_from_name: ") + (g_class_get_method_from_name ? "OK" : "FAIL"));

        g_method_get_pointer = (fn_il2cpp_method_get_pointer)GetProcAddress(h, "il2cpp_method_get_pointer");
        Logger::Log(std::string("[il2cpp] il2cpp_method_get_pointer: ") +
            (g_method_get_pointer ? "OK" : "NOT EXPORTED (fallback: MethodInfo->methodPointer @0x0)"));

        g_thread_attach = (fn_il2cpp_thread_attach)GetProcAddress(h, "il2cpp_thread_attach");
        Logger::Log(std::string("[il2cpp] il2cpp_thread_attach: ") + (g_thread_attach ? "OK" : "FAIL"));

        g_thread_detach = (fn_il2cpp_thread_detach)GetProcAddress(h, "il2cpp_thread_detach");
        Logger::Log(std::string("[il2cpp] il2cpp_thread_detach: ") + (g_thread_detach ? "OK" : "FAIL"));

        g_class_get_fields = (fn_il2cpp_class_get_fields)GetProcAddress(h, "il2cpp_class_get_fields");
        Logger::Log(std::string("[il2cpp] il2cpp_class_get_fields: ") + (g_class_get_fields ? "OK" : "NOT EXPORTED"));

        g_field_get_name = (fn_il2cpp_field_get_name)GetProcAddress(h, "il2cpp_field_get_name");
        Logger::Log(std::string("[il2cpp] il2cpp_field_get_name: ") + (g_field_get_name ? "OK" : "NOT EXPORTED"));

        g_field_get_flags = (fn_il2cpp_field_get_flags)GetProcAddress(h, "il2cpp_field_get_flags");
        Logger::Log(std::string("[il2cpp] il2cpp_field_get_flags: ") + (g_field_get_flags ? "OK" : "NOT EXPORTED"));

        g_field_get_offset = (fn_il2cpp_field_get_offset)GetProcAddress(h, "il2cpp_field_get_offset");
        Logger::Log(std::string("[il2cpp] il2cpp_field_get_offset: ") + (g_field_get_offset ? "OK" : "NOT EXPORTED"));

        g_field_static_get_value = (fn_il2cpp_field_static_get_value)GetProcAddress(h, "il2cpp_field_static_get_value");
        Logger::Log(std::string("[il2cpp] il2cpp_field_static_get_value: ") + (g_field_static_get_value ? "OK" : "NOT EXPORTED"));

        g_field_static_set_value = (fn_il2cpp_field_static_set_value)GetProcAddress(h, "il2cpp_field_static_set_value");
        Logger::Log(std::string("[il2cpp] il2cpp_field_static_set_value: ") + (g_field_static_set_value ? "OK" : "NOT EXPORTED"));

        g_resolve_icall = (fn_il2cpp_resolve_icall)GetProcAddress(h, "il2cpp_resolve_icall");
        Logger::Log(std::string("[il2cpp] il2cpp_resolve_icall: ") + (g_resolve_icall ? "OK" : "NOT EXPORTED"));

        g_class_get_methods = (fn_il2cpp_class_get_methods)GetProcAddress(h, "il2cpp_class_get_methods");
        Logger::Log(std::string("[il2cpp] il2cpp_class_get_methods: ") + (g_class_get_methods ? "OK" : "NOT EXPORTED"));

        g_method_get_name = (fn_il2cpp_method_get_name)GetProcAddress(h, "il2cpp_method_get_name");
        Logger::Log(std::string("[il2cpp] il2cpp_method_get_name: ") + (g_method_get_name ? "OK" : "NOT EXPORTED"));

        g_object_get_class = (fn_il2cpp_object_get_class)GetProcAddress(h, "il2cpp_object_get_class");
        Logger::Log(std::string("[il2cpp] il2cpp_object_get_class: ") + (g_object_get_class ? "OK" : "NOT EXPORTED"));

        g_class_get_name = (fn_il2cpp_class_get_name)GetProcAddress(h, "il2cpp_class_get_name");
        Logger::Log(std::string("[il2cpp] il2cpp_class_get_name: ") + (g_class_get_name ? "OK" : "NOT EXPORTED"));

        bool all = g_domain_get && g_domain_get_assemblies && g_assembly_get_image &&
            g_image_get_name && g_class_from_name && g_class_get_method_from_name &&
            g_thread_attach && g_thread_detach;

        Logger::Log(all ? "[il2cpp] API resolved (core set)" : "[il2cpp] API INCOMPLETE (core set)");
        return all;
    }
}