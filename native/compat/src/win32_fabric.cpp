#include "duckos/compat/win32_fabric.hpp"

#include <array>
#include <string>
#include <utility>

namespace duckos::compat {
namespace {

struct SymbolEntry {
    std::string_view module;
    std::string_view symbol;
    Win32L0Intent intent;
};

constexpr std::array symbol_catalog{
    SymbolEntry{"kernel32.dll", "CreateProcessW", Win32L0Intent::process_create},
    SymbolEntry{"kernel32.dll", "CreateProcessA", Win32L0Intent::process_create},
    SymbolEntry{"ntdll.dll", "NtCreateUserProcess", Win32L0Intent::process_create},
    SymbolEntry{"kernel32.dll", "CreateThread", Win32L0Intent::thread_create},
    SymbolEntry{"ntdll.dll", "NtCreateThreadEx", Win32L0Intent::thread_create},
    SymbolEntry{"kernel32.dll", "TerminateProcess", Win32L0Intent::process_terminate},
    SymbolEntry{"ntdll.dll", "NtTerminateProcess", Win32L0Intent::process_terminate},
    SymbolEntry{"kernel32.dll", "WaitForSingleObject", Win32L0Intent::synchronization_wait},
    SymbolEntry{"kernel32.dll", "WaitForMultipleObjects", Win32L0Intent::synchronization_wait},
    SymbolEntry{"ntdll.dll", "NtWaitForMultipleObjects", Win32L0Intent::synchronization_wait},
    SymbolEntry{"kernel32.dll", "VirtualAlloc", Win32L0Intent::virtual_memory_allocate},
    SymbolEntry{"kernel32.dll", "VirtualAllocEx", Win32L0Intent::virtual_memory_allocate},
    SymbolEntry{"ntdll.dll", "NtAllocateVirtualMemory", Win32L0Intent::virtual_memory_allocate},
    SymbolEntry{"kernel32.dll", "VirtualFree", Win32L0Intent::virtual_memory_free},
    SymbolEntry{"ntdll.dll", "NtFreeVirtualMemory", Win32L0Intent::virtual_memory_free},
    SymbolEntry{"kernel32.dll", "HeapCreate", Win32L0Intent::heap_create},
    SymbolEntry{"ntdll.dll", "RtlCreateHeap", Win32L0Intent::heap_create},
    SymbolEntry{"kernel32.dll", "HeapAlloc", Win32L0Intent::heap_allocate},
    SymbolEntry{"ntdll.dll", "RtlAllocateHeap", Win32L0Intent::heap_allocate},
    SymbolEntry{"kernel32.dll", "CreateFileW", Win32L0Intent::file_open},
    SymbolEntry{"kernel32.dll", "CreateFileA", Win32L0Intent::file_open},
    SymbolEntry{"kernel32.dll", "ReadFile", Win32L0Intent::file_transfer},
    SymbolEntry{"kernel32.dll", "WriteFile", Win32L0Intent::file_transfer},
    SymbolEntry{"kernel32.dll", "FindFirstFileW", Win32L0Intent::directory_enumerate},
    SymbolEntry{"kernel32.dll", "FindNextFileW", Win32L0Intent::directory_enumerate},
    SymbolEntry{"advapi32.dll", "RegOpenKeyExW", Win32L0Intent::registry_access},
    SymbolEntry{"advapi32.dll", "RegQueryValueExW", Win32L0Intent::registry_access},
    SymbolEntry{"advapi32.dll", "RegSetValueExW", Win32L0Intent::registry_access},
    SymbolEntry{"gdi32.dll", "BitBlt", Win32L0Intent::gdi_2d_draw},
    SymbolEntry{"gdi32.dll", "TextOutW", Win32L0Intent::gdi_2d_draw},
    SymbolEntry{"gdi32.dll", "Rectangle", Win32L0Intent::gdi_2d_draw},
    SymbolEntry{"d3d11.dll", "D3D11CreateDeviceAndSwapChain", Win32L0Intent::gpu_render_submit},
    SymbolEntry{"d3d11.dll", "D3D11CreateDevice", Win32L0Intent::gpu_render_submit},
    SymbolEntry{"dxgi.dll", "Present", Win32L0Intent::display_present},
    SymbolEntry{"xinput1_3.dll", "XInputGetState", Win32L0Intent::hid_input_poll},
    SymbolEntry{"xinput1_4.dll", "XInputGetState", Win32L0Intent::hid_input_poll},
    SymbolEntry{"ole32.dll", "CoCreateInstance", Win32L0Intent::com_object_activate},
    SymbolEntry{"ws2_32.dll", "socket", Win32L0Intent::socket_create_and_bind},
    SymbolEntry{"ws2_32.dll", "WSASocketW", Win32L0Intent::socket_create_and_bind},
    SymbolEntry{"ws2_32.dll", "send", Win32L0Intent::network_transfer},
    SymbolEntry{"ws2_32.dll", "recv", Win32L0Intent::network_transfer},
    SymbolEntry{"ws2_32.dll", "WSASend", Win32L0Intent::network_transfer},
    SymbolEntry{"ws2_32.dll", "WSARecv", Win32L0Intent::network_transfer},
    SymbolEntry{"bcrypt.dll", "BCryptEncrypt", Win32L0Intent::crypto_operation},
    SymbolEntry{"bcrypt.dll", "BCryptDecrypt", Win32L0Intent::crypto_operation},
    SymbolEntry{"kernel32.dll", "MultiByteToWideChar", Win32L0Intent::string_convert_encoding},
    SymbolEntry{"kernel32.dll", "WideCharToMultiByte", Win32L0Intent::string_convert_encoding}
};

bool ascii_case_equal(std::string_view left, std::string_view right) noexcept {
    if (left.size() != right.size()) return false;
    for (std::size_t i = 0; i < left.size(); ++i) {
        auto a = static_cast<unsigned char>(left[i]);
        auto b = static_cast<unsigned char>(right[i]);
        if (a >= static_cast<unsigned char>('A') && a <= static_cast<unsigned char>('Z')) {
            a = static_cast<unsigned char>(a + ('a' - 'A'));
        }
        if (b >= static_cast<unsigned char>('A') && b <= static_cast<unsigned char>('Z')) {
            b = static_cast<unsigned char>(b + ('a' - 'A'));
        }
        if (a != b) return false;
    }
    return true;
}

} // namespace

Win32L0Intent win32_intent_for_symbol(std::string_view module, std::string_view symbol) noexcept {
    for (const auto& entry : symbol_catalog) {
        if (ascii_case_equal(module, entry.module) && ascii_case_equal(symbol, entry.symbol)) {
            return entry.intent;
        }
    }
    return Win32L0Intent::none;
}

const char* to_string(Win32L0Intent intent) noexcept {
    switch (intent) {
    case Win32L0Intent::none: return "unmapped";
    case Win32L0Intent::process_create: return "process_create";
    case Win32L0Intent::thread_create: return "thread_create";
    case Win32L0Intent::process_terminate: return "process_terminate";
    case Win32L0Intent::synchronization_wait: return "synchronization_wait";
    case Win32L0Intent::virtual_memory_allocate: return "virtual_memory_allocate";
    case Win32L0Intent::virtual_memory_free: return "virtual_memory_free";
    case Win32L0Intent::heap_create: return "heap_create";
    case Win32L0Intent::heap_allocate: return "heap_allocate";
    case Win32L0Intent::file_open: return "file_open";
    case Win32L0Intent::file_transfer: return "file_transfer";
    case Win32L0Intent::directory_enumerate: return "directory_enumerate";
    case Win32L0Intent::registry_access: return "registry_access";
    case Win32L0Intent::gpu_render_submit: return "gpu_render_submit";
    case Win32L0Intent::display_present: return "display_present";
    case Win32L0Intent::gdi_2d_draw: return "gdi_2d_draw";
    case Win32L0Intent::audio_stream_create: return "audio_stream_create";
    case Win32L0Intent::audio_buffer_submit: return "audio_buffer_submit";
    case Win32L0Intent::hid_input_poll: return "hid_input_poll";
    case Win32L0Intent::socket_create_and_bind: return "socket_create_and_bind";
    case Win32L0Intent::network_transfer: return "network_transfer";
    case Win32L0Intent::com_object_activate: return "com_object_activate";
    case Win32L0Intent::com_method_invoke: return "com_method_invoke";
    case Win32L0Intent::crypto_operation: return "crypto_operation";
    case Win32L0Intent::string_convert_encoding: return "string_convert_encoding";
    default: return "unknown";
    }
}

Win32IntentPlan build_win32_intent_plan(const PeImageInfo& image) {
    Win32IntentPlan plan;
    plan.declarations.reserve(image.imported_symbols.size());
    for (const auto& imported : image.imported_symbols) {
        Win32IntentDeclaration declaration;
        declaration.module = imported.module;
        declaration.symbol = imported.name;
        declaration.by_ordinal = imported.by_ordinal;
        declaration.ordinal = imported.ordinal;
        declaration.module_index = imported.module_index;
        declaration.thunk_index = imported.thunk_index;
        declaration.intent = imported.by_ordinal
            ? Win32L0Intent::none
            : win32_intent_for_symbol(imported.module, imported.name);
        if (declaration.intent == Win32L0Intent::none) ++plan.unmapped_count;
        else ++plan.mapped_count;
        plan.declarations.push_back(std::move(declaration));
    }

    /* Materialization remains disabled until provider ABI, signed IGG and sandbox are wired. */
    plan.materializable = false;
    return plan;
}

} // namespace duckos::compat
