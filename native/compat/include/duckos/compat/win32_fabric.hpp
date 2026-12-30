#pragma once

#include "duckos/compat/pe_image.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace duckos::compat {

/* Numeric values are a wire contract shared with Reaper's C17 implementation. */
enum class Win32L0Intent : std::uint16_t {
    none = 0,
    process_create = 1,
    thread_create,
    process_terminate,
    synchronization_wait,
    virtual_memory_allocate,
    virtual_memory_free,
    heap_create,
    heap_allocate,
    file_open,
    file_transfer,
    directory_enumerate,
    registry_access,
    gpu_render_submit,
    display_present,
    gdi_2d_draw,
    audio_stream_create,
    audio_buffer_submit,
    hid_input_poll,
    socket_create_and_bind,
    network_transfer,
    com_object_activate,
    com_method_invoke,
    crypto_operation,
    string_convert_encoding
};

struct Win32IntentDeclaration {
    std::string module;
    std::string symbol;
    Win32L0Intent intent{Win32L0Intent::none};
    std::uint16_t ordinal{};
    bool by_ordinal{};
    std::uint32_t module_index{};
    std::uint32_t thunk_index{};
};

struct Win32IntentPlan {
    std::uint32_t version{1};
    std::vector<Win32IntentDeclaration> declarations;
    std::size_t mapped_count{};
    std::size_t unmapped_count{};
    bool materializable{};
};

Win32L0Intent win32_intent_for_symbol(std::string_view module, std::string_view symbol) noexcept;
const char* to_string(Win32L0Intent intent) noexcept;
Win32IntentPlan build_win32_intent_plan(const PeImageInfo& image);

} // namespace duckos::compat
