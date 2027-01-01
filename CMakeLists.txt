cmake_minimum_required(VERSION 3.21)
project(DuckOS VERSION 0.1.0 LANGUAGES C)
# Keep a native test target, its direct links and CTest registration together.
function(dak_add_native_test target test_name)
  cmake_parse_arguments(TEST "" "" "LINK_LIBRARIES" ${ARGN})
  add_executable(${target} ${TEST_UNPARSED_ARGUMENTS})
  if(TEST_LINK_LIBRARIES)
    target_link_libraries(${target} PRIVATE ${TEST_LINK_LIBRARIES})
  endif()
  add_test(NAME ${test_name} COMMAND ${target})
endfunction()


set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DAK_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_library(dak_boot_info STATIC
    foundation/boot_info.c
    foundation/boot_info.h
)
target_include_directories(dak_boot_info PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/foundation)

add_library(dak_product_identity STATIC
    foundation/product_identity.c
    foundation/product_identity.h
)
target_include_directories(dak_product_identity PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_product_identity PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# Shared C11 target-profile contract for DAK ISO, ANTHEM PWA and Android preview.
add_library(dak_device_target_profile STATIC
    src/device_target_profile.c
    include/dak/deployment/device_target_profile.h
)
target_include_directories(dak_device_target_profile PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(dak_device_target_profile PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
add_library(dak_kernel_invariants STATIC
    kernel/core/invariants.c
    kernel/core/invariants.h
    kernel/core/cycle_sentinel.c
    kernel/core/cycle_sentinel.h
)
target_include_directories(dak_kernel_invariants PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)

add_library(dak_kernel_subsystem_registry STATIC
    kernel/subsystems/registry.c
    kernel/subsystems/registry.h
)
target_include_directories(dak_kernel_subsystem_registry PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/subsystems
)
set_target_properties(dak_kernel_subsystem_registry PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_kernel_subsystem_registry PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_subsystem_registry PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_cpu_model PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_cpu_model INTERFACE -fsanitize=address,undefined)
endif()

add_library(dak_arch_hal STATIC
    kernel/arch/common/arch_hal.c
    kernel/arch/common/arch_hal.h
)
target_include_directories(dak_arch_hal PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/arch/common
)
target_link_libraries(dak_arch_hal PUBLIC dak_cpu_model)
set_target_properties(dak_arch_hal PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_arch_hal PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_arch_hal PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_arch_hal PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_arch_hal INTERFACE -fsanitize=address,undefined)
endif()

# Compile the existing x86-64 dispatcher against the shared policy module.
# The kernel image owns final linking of the VFS and process symbols.
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$" AND NOT MSVC)
    add_library(dak_syscall_dispatch STATIC kernel/src/syscall.c)
    target_include_directories(dak_syscall_dispatch PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/include
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
    )
    target_link_libraries(dak_syscall_dispatch PUBLIC dak_syscall_policy)
    set_target_properties(dak_syscall_dispatch PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
        target_compile_options(dak_syscall_dispatch PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
endif()

# Host-testable native systems platform: executable inspection, IPv4 protocol
# validation, kernel driver lifecycle, GPU resource/queue mediation and VM policy.
add_library(dak_systems_platform STATIC
    native/abi/executable_image.c
    kernel/net/netstack.c
    kernel/net/udp_sockets.c
    kernel/drivers/pci_config.c
    kernel/drivers/driver_registry.c
    kernel/gpu/gpu_core.c
    kernel/virt/hypervisor.c
)
target_include_directories(dak_systems_platform PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/native/abi/include
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/net
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/gpu
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/virt
)
set_target_properties(dak_systems_platform PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(MSVC)
    target_compile_options(dak_systems_platform PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_systems_platform PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

# Existing CPU compositor is made a first-class build/test target; it remains
# the deterministic fallback until a vendor GPU backend is qualified.
add_library(dak_framebuffer_compositor STATIC
    kernel/graphics/framebuffer_compositor.c
)
target_include_directories(dak_framebuffer_compositor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/graphics
)
set_target_properties(dak_framebuffer_compositor PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_framebuffer_compositor PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_framebuffer_compositor PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

add_library(dak_frame_allocator STATIC
    foundation/frame_allocator.c
    foundation/frame_allocator.h
)
target_include_directories(dak_frame_allocator
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
target_link_libraries(dak_frame_allocator PRIVATE
    dak_kernel_invariants
)

add_library(dak_kernel_system STATIC
    kernel/subsystems/system.c
    kernel/subsystems/system.h
)
target_include_directories(dak_kernel_system PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/kernel/subsystems)
target_link_libraries(dak_kernel_system PUBLIC dak_kernel_subsystem_registry)
set_target_properties(dak_kernel_system PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_kernel_system PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_system PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()

add_library(dak_idt STATIC
    foundation/idt.c
    foundation/idt.h
)
target_include_directories(dak_idt PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/foundation)

add_library(dak_gdt_descriptor STATIC
    foundation/gdt_descriptor.c
    foundation/gdt_descriptor.h
)
target_include_directories(dak_gdt_descriptor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/foundation)

add_library(dak_event_journal STATIC
    foundation/event_journal.c
    foundation/event_journal.h
)
target_include_directories(dak_event_journal PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)

# Bounded, freestanding-compatible fault classification and containment policy.
add_library(dak_fault_guard STATIC
    foundation/fault_guard.c
    foundation/fault_guard.h
)
target_include_directories(dak_fault_guard PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_fault_guard PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# Host-testable C11 policy core for bounded service recovery and crash-loop control.
add_library(dak_service_recovery STATIC
    foundation/service_recovery.c
    foundation/service_recovery.h
)
target_include_directories(dak_service_recovery PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_service_recovery PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# Host-testable C11 admission boundary for the Reaper system-program catalog.
add_library(dak_system_program_policy STATIC
    src/system_program_policy.c
    include/dak/system/program_policy.h
)
target_include_directories(dak_system_program_policy PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(dak_system_program_policy PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_system_program_policy PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_system_program_policy PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

# Shared native desktop primitives; storage reuses the canonical path normalizer.
add_library(dak_desktop_core STATIC
    native/desktop/desktop_core.c
)
target_include_directories(dak_desktop_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(dak_desktop_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(UNIX)
    target_link_libraries(dak_desktop_core PUBLIC m)
endif()
if(MSVC)
    target_compile_options(dak_desktop_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_desktop_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

# Bounded process-owned VFS over caller-owned native storage buffers.
add_library(dak_storage_vfs STATIC
    native/storage/vfs_mem.c
)
target_include_directories(dak_storage_vfs PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(dak_storage_vfs PUBLIC dak_desktop_core)
set_target_properties(dak_storage_vfs PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_storage_vfs PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_storage_vfs PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

# Bounded, heap-free kernel authority ledger; also linked into the Stage 1 image.
add_library(dak_capability_ledger STATIC
    kernel/core/capability_ledger.c
    kernel/core/capability_ledger.h
)
target_include_directories(dak_privacy_guard PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/security
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
target_link_libraries(dak_privacy_guard PUBLIC dak_event_journal)
set_target_properties(dak_privacy_guard PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# Fixed C11 layer catalogue with fail-closed maturity evidence gates.
add_library(dak_layer_matrix STATIC
    foundation/layer_matrix.c
    foundation/layer_matrix.h
)
target_include_directories(dak_layer_matrix PUBLIC    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_layer_matrix PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_layer_matrix PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_layer_matrix PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

# Bounded, read-only aggregation of Service Yard and layer-matrix observations.
add_library(dak_system_pulse STATIC
    foundation/system_pulse.c
    foundation/system_pulse.h
)
target_include_directories(dak_system_pulse PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
target_link_libraries(dak_system_pulse PUBLIC dak_layer_matrix)
set_target_properties(dak_system_pulse PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_system_pulse PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_system_pulse PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_system_pulse PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_system_pulse INTERFACE -fsanitize=address,undefined)
endif()

# Bounded buddy allocator: host-tested independently from the active Stage 1 frame allocator.
add_library(dak_buddy_allocator STATIC
    foundation/buddy_allocator.c
    foundation/buddy_allocator.h
)
target_include_directories(dak_buddy_allocator PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_buddy_allocator PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_buddy_allocator PRIVATE /W4 /sdl /experimental:c11atomics)
else()
    target_compile_options(dak_buddy_allocator PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_buddy_allocator PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_buddy_allocator INTERFACE
        -fsanitize=address,undefined
    )
endif()


# Safe logical dimensions for Mora X11 client windows, tested without an X server.
add_library(dak_mora_window_constraints STATIC
    foundation/mora_window_constraints.c
    foundation/mora_window_constraints.h
)
target_include_directories(dak_mora_window_constraints PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_mora_window_constraints PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_mora_window_constraints PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_mora_window_constraints PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()

# Host-testable visual contract for the shared Mora semantic palette.
add_library(dak_mora_theme_contract STATIC
    foundation/mora_theme_contract.c
    foundation/mora_theme_contract.h
    foundation/mora_visual_profile.c
    foundation/mora_visual_profile.h
)
target_include_directories(dak_mora_theme_contract PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_mora_theme_contract PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(UNIX)
    target_link_libraries(dak_mora_theme_contract PUBLIC m)
endif()

/* Shared, bounded C11 cursor-profile policy for Mora and DAK user-space adapters. */
add_library(dak_cursor_profile STATIC
    foundation/dak_cursor_profile.c
    foundation/dak_cursor_profile.h
)
target_include_directories(dak_cursor_profile PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_cursor_profile PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_cursor_profile PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_cursor_profile PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

# Keep the established umbrella names as interface-only compatibility aliases.
add_library(dak_interrupt_tables INTERFACE)
target_include_directories(dak_interrupt_tables INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/foundation)
target_link_libraries(dak_interrupt_tables INTERFACE dak_idt dak_gdt_descriptor)

add_library(dak_boot_contract INTERFACE)
target_include_directories(dak_boot_contract INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
target_link_libraries(DAK_boot_contract INTERFACE
    dak_boot_info
    dak_product_identity
    dak_frame_allocator
    dak_address_fabric
    dak_page_table
    dak_x86_address_space
    dakboot_elf64
    dak_kernel_dabi64_frame
    dak_kernel_invariants
    dak_kernel_ipc_ring
    dak_interrupt_tables
    dak_event_journal
    dak_fault_guard
    dak_capability_ledger
    dak_mora_theme_contract
    dak_gpu_service
)

foreach(target
    dak_boot_info
    dak_product_identity
    dak_device_target_profile
    dak_kernel_invariants
    dak_kernel_ipc_ring
    dak_frame_allocator
    dak_address_fabric
    dak_page_table
    dak_x86_address_space
    dakboot_elf64
    dak_kernel_dabi64_frame
    dak_freestanding_memory
    dak_idt
    dak_gdt_descriptor
    dak_event_journal
    dak_fault_guard
    dak_capability_ledger
    dak_agent_task_queue
)
if(MSVC)
    foreach(target IN LISTS _dak_native_targets)
        target_compile_options(${target} PRIVATE /W4 /sdl)
        if(target STREQUAL "dak_capability_ledger")
            target_compile_options(${target} PRIVATE /experimental:c11atomics)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endforeach()

add_library(dak_desktop_ipc STATIC
    foundation/desktop_ipc.c
    foundation/desktop_ipc.h
)
target_include_directories(dak_desktop_ipc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include)
set_target_properties(duckos_desktop_ipc PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_desktop_ipc PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_desktop_ipc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(DAK_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        foreach(target
            dak_boot_info
            dak_product_identity
            dak_device_target_profile
            dak_kernel_invariants
            dak_kernel_ipc_ring
            dak_frame_allocator
            dak_address_fabric
            dak_page_table
            dak_x86_address_space
            dakboot_elf64
            dak_kernel_dabi64_frame
            dak_freestanding_memory
            dak_idt
            dak_gdt_descriptor
            dak_event_journal
            dak_fault_guard
            dak_capability_ledger
        )
            target_compile_options(${target} PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(${target} INTERFACE
                -fsanitize=address,undefined
            )
        endforeach()
        target_compile_options(DAK_boot_contract INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(DAK_boot_contract INTERFACE -fsanitize=address,undefined)
    else()
        message(FATAL_ERROR "DAK_ENABLE_SANITIZERS requires GCC or Clang")
    endif()
endif()



# DAK-owned copies of Reaper-origin operating-system ABI and service runtime.
add_library(dak_reaper_system_abi STATIC
    native/reaper/src/system.c
    native/reaper/src/system_catalog.c
    native/reaper/src/dabi64.c
    native/reaper/src/dabi64_desktop.c
    native/reaper/src/dabi64_process.c
    native/reaper/src/dabi64_platform.c
)

# Pytyliki-owned portable x86-64 address and MMU admission contract.
add_library(dak_pytyliki_x86_64_mmu STATIC
    native/pytyliki/src/x86_64_mmu_contract.c
    native/pytyliki/include/pytyliki/x86_64_mmu_contract.h
)
target_include_directories(dak_pytyliki_x86_64_mmu PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/native/pytyliki/include
)
set_target_properties(dak_pytyliki_x86_64_mmu PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(MSVC)
    target_compile_options(dak_pytyliki_x86_64_mmu PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_pytyliki_x86_64_mmu PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        -ffreestanding -fno-builtin
    )
endif()

# Host-testable build of the same page-table/address-space sources used by the
# freestanding boot image. Only the invalidation callback is stubbed for host tests.
add_library(dak_kernel_address_space STATIC
    foundation/page_table.c
    foundation/dak_address_fabric.c
    kernel/arch/x86_64/address_space.c
)
target_include_directories(dak_kernel_address_space PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/arch/x86_64
    ${CMAKE_CURRENT_SOURCE_DIR}/native/pytyliki/include
)
target_link_libraries(dak_kernel_address_space PUBLIC
    dak_pytyliki_x86_64_mmu
)
target_compile_definitions(dak_kernel_address_space PRIVATE
    DAK_X86_ADDRESS_SPACE_HOST_TEST
)
set_target_properties(dak_kernel_address_space PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_kernel_address_space PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_address_space PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

add_library(dak_kernel_dabi64_frame STATIC
    kernel/process/dabi64_frame.c
    kernel/process/dabi64_frame.h
)
target_include_directories(dak_kernel_dabi64_frame PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/process
    ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include
)
set_target_properties(dak_kernel_dabi64_frame PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_kernel_dabi64_frame PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_dabi64_frame PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()


# Install the three Reaper system-program entrypoints and their ownership map.
install(FILES
    include/dak/runtime_capability.h
    DESTINATION include/dak
)
install(FILES
    mora/apps.json
    mora/theme.json
    DESTINATION share/duck/mora
)
install(FILES
    mora/rcc/language_matrix.v1.json
    DESTINATION share/duck/rcc
)
install(FILES
    kernel/duck_core.rpr
    kernel/duck_storage.rpr
    kernel/duck_net.rpr
    kernel/platform_policy.rpr
    DESTINATION share/duck/reaper/system
)
install(FILES
    platform/duck/platform_manifest.v1.json
    DESTINATION share/duck/platform
)
install(FILES
    catalogs/duck-three-system-programs.v1.json
    DESTINATION share/duck/catalogs
)
target_compile_definitions(dak_reaper_system_abi PUBLIC DAK_DABI64_STATIC=1)
target_link_libraries(dak_reaper_system_abi PUBLIC dak_semantic_runtime)

# Install the three Reaper system-program entrypoints and their ownership map.
install(FILES
    kernel/duck_core.rpr
    kernel/duck_storage.rpr
    kernel/duck_net.rpr
    kernel/duck_nocturne_codex.rpr
    DESTINATION share/duck/reaper/system
)
install(FILES
    catalogs/duck-three-system-programs.v1.json
    catalogs/dak-nocturne-codex.v1.json
    DESTINATION share/duck/catalogs
)

# OneCore ships as one Reaper entrypoint with its relative policy imports.
install(FILES
    DAK/system/onecore.rpr
    DAK/system/onecore.v1.json
    DAK/system/updater.rpr
    DESTINATION share/dak/system
)
install(FILES
    DAK/kernel/boot.rpr
    DAK/kernel/memory.rpr
    DAK/kernel/vm.rpr
    DAK/kernel/processor.rpr
    DAK/kernel/atomic.rpr
    DAK/kernel/synchronization.rpr
    DAK/kernel/syscall.rpr
    DAK/kernel/telemetry.rpr
    DESTINATION share/dak/kernel
)
install(FILES DAK/security/capabilities.rpr DESTINATION share/dak/security)
install(FILES
    DAK/drivers/abi.rpr
    DAK/drivers/dma.rpr
    DAK/drivers/mmio.rpr
    DESTINATION share/dak/drivers
)
install(FILES
    DAK/storage/path.rpr
    DAK/storage/vfs.rpr
    DAK/storage/journal.rpr
    DESTINATION share/dak/storage
)
install(FILES
    DAK/network/stack.rpr
    DAK/network/dns.rpr
    DESTINATION share/dak/network
)
install(FILES DAK/graphics/compositor.rpr DESTINATION share/dak/graphics)
install(FILES DAK/services/supervisor.rpr DESTINATION share/dak/services)
# Reaper Sovereign Kernel Ω-2027 and all relative policy imports it composes.
install(FILES
    DAK/kernel/boot_info.rpr
    DAK/kernel/scheduler.rpr
    DAK/kernel/threads.rpr
    DAK/kernel/ipc.rpr
    DAK/kernel/zero_copy_bus.rpr
    DAK/kernel/dabi64.rpr
    DAK/kernel/runtime_governor.rpr
    DAK/kernel/sovereign_kernel.rpr
    DESTINATION share/dak/kernel
)
install(FILES DAK/storage/block.rpr DESTINATION share/dak/storage)
install(FILES
    DAK/system/program_runtime.rpr
    DAK/system/build.rpr
    DAK/system/core55_registry.rpr
    DESTINATION share/dak/system
)
target_include_directories(dak_reaper_system_abi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include)
target_compile_definitions(dak_reaper_system_abi PUBLIC DAK_DABI64_STATIC)
set_target_properties(dak_reaper_system_abi PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_reaper_system_abi PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_reaper_system_abi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Desktop IPC owns the transport adapter; the Reaper-origin system/DABI64
# implementation is compiled once by dak_reaper_system_abi and reused here.
target_link_libraries(duckos_desktop_ipc PUBLIC dak_reaper_system_abi)

add_library(dak_system_runtime STATIC native/reaper/src/system_runtime.c)
target_include_directories(dak_system_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include)
target_link_libraries(dak_system_runtime PUBLIC dak_semantic_runtime)
set_target_properties(dak_system_runtime PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_system_runtime PRIVATE /W4 /sdl /experimental:c11atomics)
else()
    target_compile_options(dak_system_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Native validator for the bounded Reaper system-program request ABI.
add_library(dak_system_program_contract STATIC native/reaper/src/system_programs.c native/reaper/include/dak/system_programs.h)
target_include_directories(dak_system_program_contract PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include)
set_target_properties(dak_system_program_contract PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_system_program_contract PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_system_program_contract PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()



# Reuse DAK's sanitizer selection for the pinned Reaper-owned HYR C17 engine.
# The HYR standalone workflow remains responsible for running HYR's own test targets.
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    set(HYR_ENABLE_SANITIZERS ON CACHE BOOL
        "Enable AddressSanitizer and UndefinedBehaviorSanitizer in HYR" FORCE)
endif()

# The compiler itself remains owned by Reaper. DAK links its pinned toolchain
# only to build and qualify the DAK-owned target backends copied above.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/ecosystem/Reaper/CMakeLists.txt")
    set(REAPER_BUILD_TESTS OFF CACHE BOOL "Do not duplicate the Reaper test suite inside DAK" FORCE)
    add_subdirectory(ecosystem/Reaper reaper-toolchain-build EXCLUDE_FROM_ALL)

    # Compose the existing Reaper platform handle/capability runtime with
    # DAK's existing operation/capability-checked system host ABI.
    target_sources(dak_reaper_system_abi PRIVATE
        native/reaper/src/platform_adapter.c
    )
    target_link_libraries(dak_reaper_system_abi PUBLIC reaper_platform_runtime)

    add_library(dak_reaper_dabi64_codegen STATIC
        native/reaper/src/codegen_dak_dabi64.c
    )
    target_include_directories(dak_reaper_dabi64_codegen PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/ecosystem/Reaper/include
    )
    target_link_libraries(dak_reaper_dabi64_codegen PUBLIC dak_reaper_system_abi PRIVATE reaper_core)
    set_target_properties(dak_reaper_dabi64_codegen PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_reaper_dabi64_codegen PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_reaper_dabi64_codegen PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endif()



# Verified DAK / DAK ANTHEM release-bundle compatibility core (C11).
add_library(dak_bundle_loader STATIC
    native/installer/bundle_loader.c
    include/dak/installer/bundle_loader.h
)
target_include_directories(dak_bundle_loader PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_bundle_loader PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_bundle_loader PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_bundle_loader PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_bundle_loader PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_bundle_loader INTERFACE -fsanitize=address,undefined)
endif()

# DAK-owned Kavun visual web-search core. The host supplies HTTP and credentials.
add_library(dak_kavun_photo_search STATIC
    src/kavun_photo_search.c
    include/dak/kavun/photo_search.h
)
target_include_directories(dak_kavun_photo_search PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/native/kernel/include
)
set_target_properties(dak_kavun_photo_search PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_anthem_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_anthem_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# DAK-owned deterministic game engine core (host/user-space library; no device privileges).
add_library(dak_retro_runtime STATIC
    native/retro/runtime.c
    include/dak/retro/runtime.h
)
target_include_directories(dak_retro_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_retro_runtime PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_retro_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_retro_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(dak_game_engine STATIC
    src/game_engine.c
    src/game_assets.c
    src/game_animation.c
    src/game_render.c
    include/dak/game/engine.h
    include/dak/game/assets.h
    include/dak/game/animation.h
    include/dak/game/render.h
)
target_include_directories(dak_game_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_game_engine PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_game_engine PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_game_engine PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_game_engine PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_game_engine INTERFACE -fsanitize=address,undefined)
endif()

# Shared bounded PCM mixer for game-owned audio cues (user-space host runtime).
add_library(dak_game_audio STATIC
    src/game_audio.c
    include/dak/game/audio.h
)
target_include_directories(dak_game_audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_game_audio PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_game_audio PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_game_audio PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_game_audio PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_game_audio INTERFACE -fsanitize=address,undefined)
endif()

# DAK-owned processor control plane migrated from Reaper.

# DAK-owned, host-testable C11 graphics HAL/RHI callback boundary.
add_library(dak_gpu_runtime STATIC
    native/graphics/gpu_runtime.c
    include/dak/graphics/gpu_runtime.h
)
target_include_directories(dak_gpu_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_gpu_runtime PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_gpu_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_gpu_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
    target_compile_options(dak_gpu_runtime PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_gpu_runtime INTERFACE -fsanitize=address,undefined)
endif()

add_library(dak_processor_control STATIC native/processor_control/processor_control.c)
target_include_directories(dak_processor_control PUBLIC native/processor_control/include)
set_target_properties(dak_processor_control PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_processor_control PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_processor_control PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Bounded user-space runtime capability completion (RCC). Generated extensions
# are staged and validated by the Mora host; this library never loads kernel code.
add_library(dak_runtime_capability STATIC
    native/runtime_capability/src/runtime_capability.c
)
target_include_directories(dak_runtime_capability PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_runtime_capability PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_runtime_capability PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_runtime_capability PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_runtime_capability PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_runtime_capability INTERFACE -fsanitize=address,undefined)
endif()

# Kavun similar-image search policy and remote-candidate validation core.
add_library(dak_kavun_vision_search STATIC
    native/kavun/vision_search.c
    include/dak/kavun/vision_search.h
)
target_include_directories(dak_kavun_vision_search PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(dak_kavun_vision_search PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_kavun_vision_search PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kavun_vision_search PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_kavun_vision_search PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_kavun_vision_search INTERFACE -fsanitize=address,undefined)
endif()

option(POTREBY_BUILD_NATIVE "Build the native Qt 6 Potreby host" OFF)
if(POTREBY_BUILD_NATIVE)
    include(CheckLanguage)
    check_language(CXX)
    if(NOT CMAKE_CXX_COMPILER)
        message(FATAL_ERROR "POTREBY_BUILD_NATIVE requires a C++17 compiler")
    endif()
    if(NOT CMAKE_CXX_COMPILER_LOADED)
        enable_language(CXX)
    endif()
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
endif()

# Duck-owned GPU broker. Vendor API objects remain in trusted user-space
# providers; the kernel service owns process identity, capabilities and handles.
add_library(dak_gpu_service STATIC
    kernel/drivers/gpu/gpu_service.c
    kernel/drivers/gpu/gpu_service.h
)
target_include_directories(dak_gpu_service PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers/gpu
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
target_link_libraries(dak_gpu_service PUBLIC dak_capability_ledger)
set_target_properties(dak_gpu_service PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/approval/bin"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/approval/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/approval/lib"
)
foreach(configuration DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set_target_properties(dak_approval_money PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY_${configuration} "${CMAKE_BINARY_DIR}/approval/bin"
        RUNTIME_OUTPUT_DIRECTORY_${configuration} "${CMAKE_BINARY_DIR}/approval/bin"
        ARCHIVE_OUTPUT_DIRECTORY_${configuration} "${CMAKE_BINARY_DIR}/approval/lib"
    )
endforeach()
if(MSVC)
    target_compile_options(dak_gpu_service PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_gpu_service PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

# Add the provider only after its CMake target exists.
target_link_libraries(dak_boot_contract INTERFACE dak_gpu_service)

# Native IPv4 firewall policy and UDP socket enforcement path. The current
# network driver inventory is discovery-only; this target does not imply a NIC.
add_library(dak_kernel_net STATIC
    kernel/net/netstack.c
    kernel/net/netstack_ipv6.c
    kernel/net/udp_sockets.c
    kernel/net/firewall.c
    kernel/net/firewall_control.c
    kernel/net/firewall_system.c
    kernel/net/netstack.h
    kernel/net/udp_sockets.h
    kernel/net/firewall.h
    kernel/net/firewall_control.h
    kernel/net/firewall_system.h
)
target_include_directories(dak_kernel_net PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/net
    ${CMAKE_CURRENT_SOURCE_DIR}/native/kernel/include
)
target_link_libraries(dak_kernel_net PUBLIC dak_capability_ledger)
set_target_properties(dak_kernel_net PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_kernel_net PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_net PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
    target_link_libraries(dak_approval_cpp PUBLIC dak_approval_money)
    set_target_properties(dak_approval_cpp PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_approval_cpp PRIVATE /W4 /permissive-)
    else()
        target_compile_options(dak_approval_cpp PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_approval_money PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_approval_money PRIVATE -fsanitize=address,undefined)
endif()

# A SHA-256 and detached-signature verification boundary used by BAV. The
# kernel supplies memory primitives through DAK_CRYPTO_FREESTANDING; an
# Ed25519-capable trusted provider must still be configured at runtime.
add_library(dak_crypto_fabric STATIC
    foundation/crypto_fabric.c
    foundation/crypto_fabric.h
)
target_include_directories(dak_crypto_fabric PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_crypto_fabric PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_crypto_fabric PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_crypto_fabric PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

# BAV's process-scoped kernel firewall broker keeps raw Capability Ledger
# handles inside the kernel and binds every mutation to pid + generation.
add_library(dak_bav_kernel_enforcement STATIC
    kernel/security/bav_kernel_broker.c
    kernel/security/bav_kernel_broker.h
    kernel/security/bav_bundle.c
    kernel/security/bav_bundle.h
    kernel/security/bav_file_guard.c
    kernel/security/bav_file_guard.h
    kernel/security/bav_file_events.c
    kernel/security/bav_file_events.h
)
target_include_directories(dak_bav_kernel_enforcement PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/net
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/security
    ${CMAKE_CURRENT_SOURCE_DIR}/native/kernel/include
)
target_link_libraries(dak_bav_kernel_enforcement PUBLIC
    dak_kernel_net
    dak_capability_ledger
    dak_crypto_fabric
)
set_target_properties(dak_bav_kernel_enforcement PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_bav_kernel_enforcement PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_bav_kernel_enforcement PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

# The DABI64 loader has a final signed-BAV executable admission point. This
# target compiles the loader against the same kernel security broker used by
# the Stage 1 image; it remains a separate bring-up object until process launch
# is wired into the live scheduler.
add_library(dak_user_process_loader STATIC
    kernel/process/user_process.c
    kernel/process/user_process.h
)
target_include_directories(dak_user_process_loader PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/process
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/arch/x86_64
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/include
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/security
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include
    ${CMAKE_CURRENT_SOURCE_DIR}/dakboot/include
)
target_link_libraries(dak_user_process_loader PUBLIC
    dak_kernel_address_space
    dak_kernel_dabi64_frame
    dak_bav_kernel_enforcement
    dak_capability_ledger
)
set_target_properties(dak_user_process_loader PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_user_process_loader PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_user_process_loader PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

# Native read-only platform providers and Capability Ledger bridge.
# This library implements boot evidence, frame accounting, firewall policy,
# service registry and configuration snapshots; runtime boot wiring is separate.
add_library(dak_platform_native STATIC
    kernel/platform/platform_native.c
    kernel/platform/platform_authority.c
    kernel/platform/service_registry.c
    kernel/platform/config_store.c
    include/dak/platform/platform.h
    include/dak/platform/service_registry.h
    include/dak/platform/config_store.h
)
target_include_directories(dak_platform_native PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/net
)
target_link_libraries(dak_platform_native PUBLIC
    dak_capability_ledger
    dak_frame_allocator
    dak_kernel_net
)
set_target_properties(dak_platform_native PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_platform_native PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_platform_native PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

# DABI64 platform module consumes trusted kernel call context and native providers.
target_link_libraries(dak_reaper_system_abi PUBLIC dak_platform_native)

include(CTest)

# Canonical kernel and native-service graph. These components already existed as
# separate subprojects; connect their tested implementations to the product build.
add_subdirectory(kernel/processor)
add_subdirectory(kernel/vm)
add_subdirectory(native/input)
add_subdirectory(native/desktop)
add_subdirectory(native/storage)
add_subdirectory(native/ai_runtime)
add_subdirectory(native/approval)
add_subdirectory(native/data_engineering)
add_subdirectory(native/devtools)

# Cloud storage is an optional native service dependency, never a fake stub.
find_package(SQLite3 3.35 QUIET)
if(SQLite3_FOUND)
    add_subdirectory(native/services/ivhs_cloud)
else()
    message(STATUS "DAK Cloud service skipped: SQLite 3.35+ development files were not found")
endif()

find_package(Python3 COMPONENTS Interpreter QUIET)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(
        NAME dak-native-machine-stack-integrity
        COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_dak_reaper_stack.py
            --root ${CMAKE_CURRENT_SOURCE_DIR}
    )
endif()

# DAK Compute Fabric: local provider broker and offline CPU fallback.
add_subdirectory(native/compute-fabric)

# Native Vulkan and Direct3D 12 providers; each is enabled only when its SDK exists.
add_subdirectory(native/graphics/hardware)

# Register qualified local GPUs as ordinary Duck Compute Fabric providers.
add_library(dak_compute_hardware_provider STATIC
    native/compute-fabric/src/dak_compute_hardware_provider.c
)
target_include_directories(dak_compute_hardware_provider PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/native/compute-fabric/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(dak_compute_hardware_provider PUBLIC
    dak_compute_fabric
    dak_hardware_backend
)
set_target_properties(dak_compute_hardware_provider PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_compute_hardware_provider PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_compute_hardware_provider PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
install(TARGETS dak_compute_hardware_provider ARCHIVE DESTINATION lib)
install(FILES native/compute-fabric/include/dak_compute_hardware_provider.h
    DESTINATION include/duckos/compute)

if(BUILD_TESTING)
    add_executable(dak_compute_hardware_provider_tests
        native/compute-fabric/tests/test_compute_hardware_provider.c
    )
    target_link_libraries(dak_compute_hardware_provider_tests PRIVATE
        dak_compute_hardware_provider
    )
    if(MSVC)
        target_compile_options(dak_compute_hardware_provider_tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(dak_compute_hardware_provider_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -UNDEBUG
        )
    endif()
    add_test(NAME dak-compute-hardware-provider
        COMMAND dak_compute_hardware_provider_tests
    )
endif()

# Consume the exact Pytyliki-owned source from the pinned submodule without
# importing its complete workstation build into the OS build graph.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/ecosystem/Pytyliki/src/offline_tensor.c")
    add_library(dak_pytyliki_offline_tensor STATIC
        ecosystem/Pytyliki/src/offline_tensor.c
    )
    target_include_directories(dak_pytyliki_offline_tensor PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/ecosystem/Pytyliki/src
    )
    set_target_properties(dak_pytyliki_offline_tensor PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_pytyliki_offline_tensor PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_pytyliki_offline_tensor PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()

    add_library(dak_compute_pytyliki_cpu_provider STATIC
        native/compute-fabric/src/dak_compute_pytyliki_provider.c
    )
    target_include_directories(dak_compute_pytyliki_cpu_provider PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/native/compute-fabric/include
    )
    target_link_libraries(dak_compute_pytyliki_cpu_provider PUBLIC
        dak_compute_fabric
        dak_pytyliki_offline_tensor
    )
    set_target_properties(dak_compute_pytyliki_cpu_provider PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_compute_pytyliki_cpu_provider PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_compute_pytyliki_cpu_provider PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()

    if(BUILD_TESTING)
        add_executable(dak_compute_pytyliki_provider_tests
            native/compute-fabric/tests/test_compute_pytyliki_provider.c
        )
        target_link_libraries(dak_compute_pytyliki_provider_tests PRIVATE
            dak_compute_pytyliki_cpu_provider
        )
        if(MSVC)
            target_compile_options(dak_compute_pytyliki_provider_tests PRIVATE /W4 /sdl)
        else()
            target_compile_options(dak_compute_pytyliki_provider_tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
            )
        endif()
        add_test(NAME dak-pytyliki-offline-cpu-provider
            COMMAND dak_compute_pytyliki_provider_tests)
    endif()

    install(TARGETS dak_pytyliki_offline_tensor dak_compute_pytyliki_cpu_provider
        ARCHIVE DESTINATION lib)
    install(FILES native/compute-fabric/include/dak_compute_pytyliki_provider.h
        DESTINATION include/duckos/compute)
endif()

# Potreby consumes the DAK game engine and the vendored HopeYouRise runtime.
# Use the full pinned Reaper checkout as the canonical HopeYouRise runtime.
if(TARGET hyr)
    add_subdirectory(integrations/hope_you_rise)
endif()

# Bounded ELF64 loading and initial argc/argv/envp stack-image primitives.
# This host-testable contract is part of the root DAK build and CTest graph.
add_subdirectory(native/process)

add_subdirectory(projects/potreby)

# Double-Hyper composes the checked GPU runtime with a bounded
# two-adapter planner. Physical submission stays with trusted providers.
add_library(dak_graphics_runtime STATIC
    native/graphics/gpu_runtime.c
    native/graphics/double_hyper.c
)
target_include_directories(dak_graphics_runtime PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(dak_graphics_runtime PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_graphics_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_graphics_runtime PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

# Native DAK Atomic Update & Recovery core (host-testable C11 policy engine).
add_subdirectory(aur)

# User-space IVHS app install policy is separate from system-image A/B updates.
add_subdirectory(native/pkg)

if(BUILD_TESTING)
    add_executable(dak_desktop_core_tests native/desktop/tests/test_desktop_core.c)
    target_link_libraries(dak_desktop_core_tests PRIVATE dak_desktop_core)
    if(MSVC)
        target_compile_options(dak_desktop_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_desktop_core_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-desktop-core COMMAND dak_desktop_core_tests)

    add_executable(dak_storage_vfs_tests native/storage/tests/test_vfs_mem.c)
    target_link_libraries(dak_storage_vfs_tests PRIVATE dak_storage_vfs)
    if(MSVC)
        target_compile_options(dak_storage_vfs_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_storage_vfs_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-storage-vfs COMMAND dak_storage_vfs_tests)

    add_executable(dak_mora_window_constraints_tests tests/test_mora_window_constraints.c)
    target_link_libraries(dak_mora_window_constraints_tests PRIVATE dak_mora_window_constraints)
    if(MSVC)
        target_compile_options(dak_mora_window_constraints_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mora_window_constraints_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME dak-mora-window-constraints COMMAND dak_mora_window_constraints_tests)
endif()

if(BUILD_TESTING)

    add_executable(dak_kernel_device_classes_tests tests/test_device_classes.c)
    target_link_libraries(dak_kernel_device_classes_tests PRIVATE dak_kernel_device_classes)
    set_target_properties(dak_kernel_device_classes_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_kernel_device_classes_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_device_classes_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror        )
    endif()
    add_test(NAME dak-kernel-device-classes COMMAND dak_kernel_device_classes_tests)

    add_executable(dak_kernel_device_classes_tests tests/test_device_classes.c)
    target_link_libraries(dak_kernel_device_classes_tests PRIVATE dak_kernel_device_classes)
    set_target_properties(dak_kernel_device_classes_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_kernel_device_classes_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_device_classes_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-kernel-device-classes COMMAND dak_kernel_device_classes_tests)

    add_executable(dak_kernel_device_classes_tests tests/test_device_classes.c)
    target_link_libraries(dak_kernel_device_classes_tests PRIVATE dak_kernel_device_classes)
    set_target_properties(dak_kernel_device_classes_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_kernel_device_classes_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_device_classes_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-kernel-device-classes COMMAND dak_kernel_device_classes_tests)

    add_executable(dak_hid_input_tests tests/test_hid_input.c)
    target_link_libraries(dak_hid_input_tests PRIVATE dak_input_stack)
    add_executable(dak_bluetooth_input_tests tests/test_bluetooth_input.c)
    target_link_libraries(dak_bluetooth_input_tests PRIVATE dak_input_stack)
    foreach(input_test_target dak_hid_input_tests dak_bluetooth_input_tests)
        if(MSVC)
            target_compile_options(${input_test_target} PRIVATE /W4 /sdl)
        else()
            target_compile_options(${input_test_target} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
            )
        endif()
    endforeach()
    add_test(NAME dak-hid-input COMMAND dak_hid_input_tests)
    add_test(NAME dak-bluetooth-input COMMAND dak_bluetooth_input_tests)

    add_executable(dak_xhci_ring_tests tests/test_xhci_ring.c)
    target_link_libraries(dak_xhci_ring_tests PRIVATE dak_xhci_ring)
    if(MSVC)
        target_compile_options(dak_xhci_ring_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_xhci_ring_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-xhci-ring COMMAND dak_xhci_ring_tests)

    add_executable(dak_sovereign_native_api_tests tests/test_sovereign_native_api.c)
    target_link_libraries(dak_sovereign_native_api_tests PRIVATE dak_frame_allocator dak_reaper_system_abi)
    set_target_properties(dak_sovereign_native_api_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(dak_sovereign_native_api_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_sovereign_native_api_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME dak-sovereign-native-api-bootstrap
        COMMAND dak_sovereign_native_api_tests)

    add_executable(dak_dakboot_elf64_tests
        tests/test_elf64.c
        dakboot/core/elf64.c)
    target_include_directories(dak_dakboot_elf64_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/dakboot/include)
    set_target_properties(dak_dakboot_elf64_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(dak_dakboot_elf64_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_dakboot_elf64_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME dak-dakboot-elf64-dabi64-note-admission
        COMMAND dak_dakboot_elf64_tests)

    add_executable(dak_pytyliki_dabi64_contract_tests
        tests/test_pytyliki_dabi64_contract.c)
    target_include_directories(dak_pytyliki_dabi64_contract_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    set_target_properties(dak_pytyliki_dabi64_contract_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(dak_pytyliki_dabi64_contract_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_pytyliki_dabi64_contract_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME dak-pytyliki-dabi64-v1-layout-contract
        COMMAND dak_pytyliki_dabi64_contract_tests)

    add_executable(dak_gpu_service_tests tests/test_gpu_service.c)
    target_link_libraries(dak_gpu_service_tests PRIVATE dak_gpu_service dak_capability_ledger)
    set_target_properties(dak_gpu_service_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_gpu_service_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_gpu_service_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-x86-page-table-contracts COMMAND dak_page_table_tests)

    add_executable(dak_x86_address_space_tests tests/test_x86_address_space.c)
    target_link_libraries(dak_x86_address_space_tests PRIVATE dak_x86_address_space)
    set_target_properties(dak_x86_address_space_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_x86_address_space_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_x86_address_space_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-x86-128-address-space-isolation COMMAND dak_x86_address_space_tests)

    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_gpu_service_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_gpu_service_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-gpu-service-capability-contracts COMMAND dak_gpu_service_tests)

    add_executable(dak_system_program_policy_tests tests/test_system_program_policy.c)
    target_link_libraries(dak_system_program_policy_tests PRIVATE dak_system_program_policy)
    set_target_properties(dak_system_program_policy_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_system_program_policy_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_system_program_policy_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-system-program-policy-v1 COMMAND dak_system_program_policy_tests)

    add_executable(dak_system_program_contract_tests tests/test_system_programs_4563.c)
    target_link_libraries(dak_system_program_contract_tests PRIVATE dak_system_program_contract)
    if(MSVC)
        target_compile_options(dak_system_program_contract_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_system_program_contract_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME dak-system-program-contract COMMAND dak_system_program_contract_tests)

    add_executable(dak_i18n_locale_tests tests/test_i18n_locale.c)
    target_link_libraries(dak_i18n_locale_tests PRIVATE dak_i18n_locale)
    set_target_properties(dak_i18n_locale_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_i18n_locale_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_i18n_locale_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-i18n-locale-contract COMMAND dak_i18n_locale_tests)

    add_executable(dak_hid_input_tests tests/test_hid_input.c)
    target_link_libraries(dak_hid_input_tests PRIVATE dak_input_stack)
    add_executable(dak_bluetooth_input_tests tests/test_bluetooth_input.c)
    target_link_libraries(dak_bluetooth_input_tests PRIVATE dak_input_stack)
    foreach(input_test_target dak_hid_input_tests dak_bluetooth_input_tests)
        if(MSVC)
            target_compile_options(${input_test_target} PRIVATE /W4 /sdl)
        else()
            target_compile_options(${input_test_target} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
            )
        endif()
    endforeach()
    add_test(NAME dak-hid-input COMMAND dak_hid_input_tests)
    add_test(NAME dak-bluetooth-input COMMAND dak_bluetooth_input_tests)

    add_executable(dak_gpu_service_tests tests/test_gpu_service.c)
    target_link_libraries(dak_gpu_service_tests PRIVATE dak_gpu_service dak_capability_ledger)
    set_target_properties(dak_gpu_service_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_gpu_service_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_gpu_service_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_gpu_service_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_gpu_service_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-gpu-service-capability-contracts COMMAND dak_gpu_service_tests)

    add_executable(dak_graphics_runtime_tests
        native/graphics/tests/test_gpu_runtime.c
    )
    target_link_libraries(dak_graphics_runtime_tests PRIVATE dak_graphics_runtime)
    add_test(NAME dak-gpu-runtime-contracts COMMAND dak_graphics_runtime_tests)

    add_executable(dak_double_hyper_tests
        native/graphics/tests/test_double_hyper.c
    )
    target_link_libraries(dak_double_hyper_tests PRIVATE dak_graphics_runtime)
    add_test(NAME dak-double-hyper-contracts COMMAND dak_double_hyper_tests)

    add_executable(dak_kernel_net_firewall_tests tests/test_kernel_net_firewall.c)
    target_link_libraries(dak_kernel_net_firewall_tests PRIVATE dak_kernel_net)
    if(MSVC)
        target_compile_options(dak_kernel_net_firewall_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_net_firewall_tests PRIVATE
            -Wall -Wextra -Wpedantic -Werror
        )
    endif()
    add_test(NAME dak-kernel-net-firewall COMMAND dak_kernel_net_firewall_tests)

    add_executable(dak_bav_kernel_enforcement_tests
        tests/test_bav_kernel_broker.c
    )
    target_link_libraries(dak_bav_kernel_enforcement_tests PRIVATE
        dak_bav_kernel_enforcement
    )
    if(MSVC)
        target_compile_options(dak_bav_kernel_enforcement_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_bav_kernel_enforcement_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-bav-kernel-enforcement COMMAND dak_bav_kernel_enforcement_tests)

    add_executable(dak_bav_vfs_hook_tests
        tests/test_bav_vfs_hooks.c
        native/kernel/src/duck_vfs.c
    )
    target_include_directories(dak_bav_vfs_hook_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/native/kernel/include
    )
    set_target_properties(dak_bav_vfs_hook_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_bav_vfs_hook_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_bav_vfs_hook_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-bav-vfs-hooks COMMAND dak_bav_vfs_hook_tests)

    add_executable(dak_bav_bundle_guard_tests
        tests/test_bav_bundle_guard.c
        native/kernel/src/duck_vfs.c
    )
    target_include_directories(dak_bav_bundle_guard_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/security
        ${CMAKE_CURRENT_SOURCE_DIR}/foundation
        ${CMAKE_CURRENT_SOURCE_DIR}/native/kernel/include
    )
    target_link_libraries(dak_bav_bundle_guard_tests PRIVATE
        dak_bav_kernel_enforcement
    )
    set_target_properties(dak_bav_bundle_guard_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_bav_bundle_guard_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_bav_bundle_guard_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-bav-bundle-guard COMMAND dak_bav_bundle_guard_tests)

    add_executable(dak_bundle_loader_tests native/installer/tests/test_bundle_loader.c)
    target_link_libraries(dak_bundle_loader_tests PRIVATE dak_bundle_loader)
    if(MSVC)
        target_compile_options(dak_bundle_loader_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_bundle_loader_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_bundle_loader_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_bundle_loader_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-bundle-loader-contracts COMMAND dak_bundle_loader_tests)

    add_executable(dak_kernel_net_firewall_tests tests/test_kernel_net_firewall.c)
    target_link_libraries(dak_kernel_net_firewall_tests PRIVATE dak_kernel_net)
    if(MSVC)
        target_compile_options(dak_kernel_net_firewall_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_net_firewall_tests PRIVATE
            -Wall -Wextra -Wpedantic -Werror
        )
    endif()
    add_test(NAME dak-kernel-net-firewall COMMAND dak_kernel_net_firewall_tests)

    add_executable(dak_product_identity_tests tests/test_product_identity.c)
    target_link_libraries(dak_product_identity_tests PRIVATE dak_product_identity)
    if(MSVC)
        target_compile_options(dak_product_identity_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_product_identity_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-product-identity-contract COMMAND dak_product_identity_tests)

    add_executable(dak_device_target_profile_tests tests/test_device_target_profile.c)
    target_link_libraries(dak_device_target_profile_tests PRIVATE dak_device_target_profile)
    set_target_properties(dak_device_target_profile_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_device_target_profile_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_device_target_profile_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-device-target-profile-contract COMMAND dak_device_target_profile_tests)

    add_executable(dak_freestanding_memory_tests tests/test_freestanding_memory.c)
    target_link_libraries(dak_freestanding_memory_tests PRIVATE dak_freestanding_memory)
    set_target_properties(dak_freestanding_memory_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_freestanding_memory_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_freestanding_memory_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-freestanding-memory-runtime COMMAND dak_freestanding_memory_tests)

    add_executable(dak_address_fabric_tests tests/test_dak_address_fabric.c)
    target_link_libraries(dak_address_fabric_tests PRIVATE dak_address_fabric)
    add_test(NAME dak-address-fabric-128-level COMMAND dak_address_fabric_tests)

    add_executable(dak_page_table_tests tests/test_page_table.c)
    target_link_libraries(dak_page_table_tests PRIVATE dak_page_table)
    add_test(NAME dak-x86-page-table-contracts COMMAND dak_page_table_tests)

    add_executable(dak_x86_address_space_tests tests/test_x86_address_space.c)
    target_link_libraries(dak_x86_address_space_tests PRIVATE dak_x86_address_space)
    add_test(NAME dak-x86-process-address-space-isolation COMMAND dak_x86_address_space_tests)

    add_executable(dakboot_elf64_tests tests/test_elf64.c)
    target_link_libraries(dakboot_elf64_tests PRIVATE dakboot_elf64)
    add_test(NAME dakboot-elf64-pt-load-contracts COMMAND dakboot_elf64_tests)

    add_executable(dakboot_core_tests
        tests/test_dakboot_core.c
        dakboot/core/arena.c
        dakboot/core/config.c
    )
    target_link_libraries(dakboot_core_tests PRIVATE dakboot_elf64)
    target_include_directories(dakboot_core_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/dakboot/include
    )
    set_target_properties(dakboot_core_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dakboot_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dakboot_core_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dakboot-core-contracts COMMAND dakboot_core_tests)

    add_executable(dak_kernel_dabi64_frame_tests tests/test_dabi64_frame.c)
    target_link_libraries(dak_kernel_dabi64_frame_tests PRIVATE dak_kernel_dabi64_frame)
    add_test(NAME dak-kernel-dabi64-frame-contracts COMMAND dak_kernel_dabi64_frame_tests)

    add_executable(dak_mesh4_tests tests/test_mesh4.c)
    target_link_libraries(dak_mesh4_tests PRIVATE dak_mesh4)
    set_target_properties(dak_mesh4_tests PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(dak_mesh4_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mesh4_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-repository-mesh-a4 COMMAND dak_mesh4_tests)

    add_executable(dak_reaper_app_request_tests tests/test_reaper_app_request.c)
    target_link_libraries(dak_reaper_app_request_tests PRIVATE dak_reaper_app_request)
    set_target_properties(dak_reaper_app_request_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_reaper_app_request_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_reaper_app_request_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-reaper-app-request-contracts COMMAND dak_reaper_app_request_tests)

    add_executable(dak_kernel_ipc_ring_tests tests/test_kernel_ipc_ring.c)
    target_link_libraries(dak_kernel_ipc_ring_tests PRIVATE dak_kernel_ipc_ring)
    set_target_properties(dak_kernel_ipc_ring_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_kernel_ipc_ring_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_ipc_ring_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_kernel_ipc_ring_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_kernel_ipc_ring_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-kernel-ipc-ring COMMAND dak_kernel_ipc_ring_tests)

    add_executable(dak_vm_config_tests tests/test_vm_config.c)
    target_link_libraries(dak_vm_config_tests PRIVATE dak_vm_config)
    set_target_properties(dak_vm_config_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_vm_config_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_vm_config_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_vm_config_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_vm_config_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-vm-config-contract COMMAND dak_vm_config_tests)

    add_executable(dak_component_fabric_tests tests/test_component_fabric.c)
    target_link_libraries(dak_component_fabric_tests PRIVATE dak_component_fabric)
    set_target_properties(dak_component_fabric_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_component_fabric_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(dak_component_fabric_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_component_fabric_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_component_fabric_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-component-fabric-graph COMMAND dak_component_fabric_tests)

    add_executable(dak_initramfs_validator_tests
        native/tests/test_initramfs_validator.c
    )
    target_link_libraries(dak_initramfs_validator_tests PRIVATE
        dak_initramfs_validator
    )
    set_target_properties(dak_initramfs_validator_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_initramfs_validator_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_initramfs_validator_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_initramfs_validator_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_initramfs_validator_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-initramfs-validator
        COMMAND dak_initramfs_validator_tests
    )

    add_executable(dak_settings_contract_tests tests/test_settings_contract.c)
    target_link_libraries(dak_settings_contract_tests PRIVATE dak_settings_contract)
    set_target_properties(dak_settings_contract_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_settings_contract_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_settings_contract_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-settings-scope-contract COMMAND dak_settings_contract_tests)

    add_executable(dak_approval_money_tests native/approval/tests/test_money.c)
    target_link_libraries(dak_approval_money_tests PRIVATE dak_approval_money)
    set_target_properties(dak_approval_money_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_approval_money_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_approval_money_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-approval-money-contracts COMMAND dak_approval_money_tests)

    if(DAK_APPROVAL_HAS_CXX)
        add_executable(dak_approval_cpp_tests tests/cpp/test_approval_money.cpp)
        target_link_libraries(dak_approval_cpp_tests PRIVATE dak_approval_cpp)
        set_target_properties(dak_approval_cpp_tests PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options(dak_approval_cpp_tests PRIVATE /W4 /permissive-)
        else()
            target_compile_options(dak_approval_cpp_tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow
            )
        endif()
        add_test(NAME dak-approval-cpp-adapter COMMAND dak_approval_cpp_tests)
    endif()

    add_executable(dak_boot_log_assert_tests tests/test_boot_log_assert.c)
    target_link_libraries(dak_boot_log_assert_tests PRIVATE dak_boot_log_assert_core)
    set_target_properties(dak_boot_log_assert_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_boot_log_assert_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_boot_log_assert_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-boot-log-assert-contracts COMMAND dak_boot_log_assert_tests)

    add_executable(dak_moi_photo_contract_tests
        projects/vertical-wardrobe/native/tests/test_photo_asset_contract.c
    )
    target_link_libraries(dak_moi_photo_contract_tests PRIVATE dak_moi_photo_contract)
    set_target_properties(dak_moi_photo_contract_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_moi_photo_contract_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_moi_photo_contract_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME dak-moi-photo-asset-contract COMMAND dak_moi_photo_contract_tests)

    add_executable(dak_gpu_runtime_tests native/graphics/tests/test_gpu_runtime.c)
    target_link_libraries(dak_gpu_runtime_tests PRIVATE dak_gpu_runtime)
    set_target_properties(dak_gpu_runtime_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_gpu_runtime_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(dak_gpu_runtime_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$")
        target_compile_options(dak_gpu_runtime_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_gpu_runtime_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-gpu-runtime-contracts COMMAND dak_gpu_runtime_tests)


    add_executable(dak_resource_policy_tests tests/test_resource_policy.c)
    target_link_libraries(dak_resource_policy_tests PRIVATE dak_resource_policy)
    set_target_properties(dak_resource_policy_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_resource_policy_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_resource_policy_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-resource-policy-contracts COMMAND dak_resource_policy_tests)

    add_executable(dak_capability_ledger_tests tests/test_capability_ledger.c)
    target_link_libraries(dak_capability_ledger_tests PRIVATE dak_capability_ledger)
    set_target_properties(dak_capability_ledger_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_capability_ledger_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_capability_ledger_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_capability_ledger_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_capability_ledger_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-kernel-capability-ledger-v1 COMMAND dak_capability_ledger_tests)

    add_executable(dak_capability_ledger_tests tests/test_capability_ledger.c)
    target_link_libraries(dak_capability_ledger_tests PRIVATE dak_capability_ledger)
    set_target_properties(dak_capability_ledger_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_capability_ledger_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_capability_ledger_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_capability_ledger_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_capability_ledger_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-kernel-capability-ledger-v1 COMMAND dak_capability_ledger_tests)

    add_executable(dak_mora_theme_contract_tests tests/test_mora_theme_contract.c)
    target_link_libraries(dak_mora_theme_contract_tests PRIVATE dak_mora_theme_contract)
    set_target_properties(dak_mora_theme_contract_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_mora_theme_contract_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mora_theme_contract_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-mora-theme-contract COMMAND dak_mora_theme_contract_tests)
    add_executable(dak_mora_layout_contract_tests tests/test_mora_layout_contract.c)
    target_link_libraries(dak_mora_layout_contract_tests PRIVATE dak_mora_layout_contract)
    set_target_properties(dak_mora_layout_contract_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_mora_layout_contract_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mora_layout_contract_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-mora-layout-contract COMMAND dak_mora_layout_contract_tests)

    add_executable(dak_cursor_profile_tests tests/test_dak_cursor_profile.c)
    target_link_libraries(dak_cursor_profile_tests PRIVATE dak_cursor_profile)
    set_target_properties(dak_cursor_profile_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_cursor_profile_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_cursor_profile_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-cursor-profile-contract COMMAND dak_cursor_profile_tests)

    add_executable(dak_effect_policy_tests tests/test_effect_policy.c)
    target_link_libraries(dak_effect_policy_tests PRIVATE dak_capability_ledger)
    set_target_properties(dak_effect_policy_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_effect_policy_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_effect_policy_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-effect-capability-enforcement COMMAND dak_effect_policy_tests)

    add_executable(dak_noo_lan_policy_tests tests/test_noo_lan_policy.c)
    target_link_libraries(dak_noo_lan_policy_tests PRIVATE dak_noo_lan_policy)
    set_target_properties(dak_noo_lan_policy_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_noo_lan_policy_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_noo_lan_policy_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_noo_lan_policy_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_noo_lan_policy_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-noo-lan-policy COMMAND dak_noo_lan_policy_tests)

    add_executable(dak_kavun_photo_search_tests tests/test_kavun_photo_search.c)
    target_link_libraries(dak_kavun_photo_search_tests PRIVATE dak_kavun_photo_search)
    set_target_properties(dak_kavun_photo_search_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_kavun_photo_search_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kavun_photo_search_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_kavun_photo_search_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_kavun_photo_search_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-kavun-photo-search-contracts COMMAND dak_kavun_photo_search_tests)

    add_executable(dak_retro_runtime_tests tests/test_retro_runtime.c)
    target_link_libraries(dak_retro_runtime_tests PRIVATE dak_retro_runtime)
    set_target_properties(dak_retro_runtime_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_retro_runtime_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_retro_runtime_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-retro-runtime-contracts COMMAND dak_retro_runtime_tests)

    add_executable(dak_mora_theme_contract_tests tests/test_mora_theme_contract.c)
    target_link_libraries(dak_mora_theme_contract_tests PRIVATE dak_mora_theme_contract)
    set_target_properties(dak_mora_theme_contract_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_mora_theme_contract_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mora_theme_contract_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-mora-theme-contract COMMAND dak_mora_theme_contract_tests)

    add_executable(dak_game_engine_tests tests/test_game_engine.c)
    target_link_libraries(dak_game_engine_tests PRIVATE dak_game_engine)
    set_target_properties(dak_game_engine_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_game_engine_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_game_engine_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_engine_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_game_engine_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-game-engine-core COMMAND dak_game_engine_tests)

    add_executable(dak_hyr_host_tests tests/test_hyr_host.c)
    target_link_libraries(dak_hyr_host_tests PRIVATE dak_hyr_host)
    set_target_properties(dak_hyr_host_tests PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(dak_hyr_host_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(dak_hyr_host_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_hyr_host_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_hyr_host_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-hyr-host-adapter COMMAND dak_hyr_host_tests)

    add_executable(dak_game_hope_you_rise_bridge_tests tests/test_game_hope_you_rise_bridge.c)
    target_link_libraries(dak_game_hope_you_rise_bridge_tests PRIVATE dak_game_hope_you_rise_bridge)
    set_target_properties(dak_game_hope_you_rise_bridge_tests PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(dak_game_hope_you_rise_bridge_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(dak_game_hope_you_rise_bridge_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_hope_you_rise_bridge_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_game_hope_you_rise_bridge_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-game-hope-you-rise-bridge COMMAND dak_game_hope_you_rise_bridge_tests)

    if(TARGET dak_hope_you_rise)
        add_executable(dak_hyr_engine_adapter_tests tests/test_hyr_engine_adapter.c)
        target_link_libraries(dak_hyr_engine_adapter_tests PRIVATE dak_hope_you_rise)
        set_target_properties(dak_hyr_engine_adapter_tests PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
        if(MSVC)
            target_compile_options(dak_hyr_engine_adapter_tests PRIVATE /W4 /sdl /UNDEBUG)
        else()
            target_compile_options(dak_hyr_engine_adapter_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        endif()
        if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(dak_hyr_engine_adapter_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(dak_hyr_engine_adapter_tests PRIVATE -fsanitize=address,undefined)
        endif()
        add_test(NAME dak-hyr-engine-adapter COMMAND dak_hyr_engine_adapter_tests)
    endif()
dak_add_native_test("dak_processor_control_tests" "dak-processor-control-contracts" "native/processor_control/tests/test_processor_control.c" LINK_LIBRARIES "dak_processor_control")

    add_executable(dak_runtime_capability_tests
        native/runtime_capability/tests/test_runtime_capability.c
    )
    target_link_libraries(dak_runtime_capability_tests PRIVATE dak_runtime_capability)
    set_target_properties(dak_runtime_capability_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_runtime_capability_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_runtime_capability_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_runtime_capability_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_runtime_capability_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-runtime-capability-contracts COMMAND dak_runtime_capability_tests)

    if(TARGET potreby_x11_renderer)
        add_executable(potreby_x11_renderer_tests
            projects/potreby/integration/tests/test_potreby_x11_renderer.cpp
        )
        target_link_libraries(potreby_x11_renderer_tests PRIVATE
            potreby_x11_renderer
            dak_game_engine
        )
        set_target_properties(potreby_x11_renderer_tests PROPERTIES
            CXX_STANDARD 20
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options(potreby_x11_renderer_tests PRIVATE /W4 /sdl)
        else()
            target_compile_options(potreby_x11_renderer_tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow
            )
        endif()
        if(DAK_ENABLE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(potreby_x11_renderer_tests PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(potreby_x11_renderer_tests PRIVATE
                -fsanitize=address,undefined
            )
        endif()

        find_program(POTREBY_XVFB_RUN xvfb-run)
        if(POTREBY_XVFB_RUN)
            add_test(NAME potreby-x11-glx-renderer
                COMMAND ${POTREBY_XVFB_RUN} -a
                    -s "-screen 0 1280x720x24 +extension GLX"
                    $<TARGET_FILE:potreby_x11_renderer_tests>
                    ${CMAKE_BINARY_DIR}/potreby-x11-renderer-regression.ppm
                    ${CMAKE_BINARY_DIR}/potreby-x11-renderer-metrics.json
            )
            set_tests_properties(potreby-x11-glx-renderer PROPERTIES
                ENVIRONMENT "LIBGL_ALWAYS_SOFTWARE=1;MESA_GL_VERSION_OVERRIDE=3.3"
                TIMEOUT 90
            )

            find_package(Python3 COMPONENTS Interpreter QUIET)
            if(Python3_Interpreter_FOUND)
                add_test(NAME potreby-x11-visual-regression
                    COMMAND ${Python3_EXECUTABLE}
                        ${CMAKE_CURRENT_SOURCE_DIR}/projects/potreby/tools/verify_glx_regression.py
                        ${CMAKE_BINARY_DIR}/potreby-x11-renderer-regression.ppm
                        ${CMAKE_BINARY_DIR}/potreby-x11-renderer-metrics.json
                )
                set_tests_properties(potreby-x11-visual-regression PROPERTIES
                    DEPENDS potreby-x11-glx-renderer
                    TIMEOUT 15
                )
            endif()
        else()
            message(WARNING "xvfb-run was not found; the GLX screenshot regression is not registered.")
        endif()
    endif()


    add_executable(dak_installer_safety_tests tests/test_installer_safety.c)
    target_link_libraries(dak_installer_safety_tests PRIVATE dak_installer_safety)
    set_target_properties(dak_installer_safety_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_installer_safety_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_installer_safety_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_installer_safety_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_installer_safety_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-installer-safety-contracts COMMAND dak_installer_safety_tests)

    add_executable(dak_kavun_vision_search_tests native/kavun/tests/test_vision_search.c)
    target_link_libraries(dak_kavun_vision_search_tests PRIVATE dak_kavun_vision_search)
    set_target_properties(dak_kavun_vision_search_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_kavun_vision_search_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kavun_vision_search_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_kavun_vision_search_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_kavun_vision_search_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-kavun-vision-search-contracts COMMAND dak_kavun_vision_search_tests)


    if(TARGET dak_reaper_dabi64_codegen)
dak_add_native_test("dak_reaper_dabi64_program_tests" "dak-reaper-dabi64-program-runtime" "native/reaper/tests/test_dabi64_program.c" LINK_LIBRARIES "dak_reaper_dabi64_codegen" "reaper_core")
dak_add_native_test("dak_reaper_codegen_tests" "dak-reaper-dabi64-codegen" "native/reaper/tests/test_dak_codegen.c" LINK_LIBRARIES "dak_reaper_dabi64_codegen" "reaper_core")
    endif()


    # The boot-time ELF64 parser is also built and tested as a hosted C11 unit.
    add_executable(dak_kernel_process_elf64_tests
        tests/test_process_elf64.c
        kernel/process/elf64.c
    )
    target_include_directories(dak_kernel_process_elf64_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/process
    )
    set_target_properties(dak_kernel_process_elf64_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_kernel_process_elf64_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_process_elf64_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-kernel-process-elf64 COMMAND dak_kernel_process_elf64_tests)

    # Test the imported DAK-owned Reaper ABI and system-service implementation.
    if(TARGET reaper_platform_runtime)
        # Compile the legacy include path only: it must forward to the one DAK
        # implementation and must not reintroduce a second host adapter.
        add_library(dak_reaper_host_legacy_header_check OBJECT
            tests/test_reaper_host.c
        )
        target_include_directories(dak_reaper_host_legacy_header_check PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
        )
        target_link_libraries(dak_reaper_host_legacy_header_check PRIVATE
            reaper_platform_runtime
        )
        set_target_properties(dak_reaper_host_legacy_header_check PROPERTIES
            C_STANDARD 17
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )

        add_executable(dak_reaper_platform_adapter_tests
            native/reaper/tests/test_platform_adapter.c
        )
        target_link_libraries(dak_reaper_platform_adapter_tests PRIVATE
            dak_reaper_system_abi
        )
        set_target_properties(dak_reaper_platform_adapter_tests PROPERTIES
            C_STANDARD 17
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options(dak_reaper_platform_adapter_tests PRIVATE /W4 /UNDEBUG /sdl)
        else()
            target_compile_options(dak_reaper_platform_adapter_tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endif()
        add_test(NAME dak-reaper-platform-system-bridge-v1
            COMMAND dak_reaper_platform_adapter_tests
        )
    endif()

    add_executable(dak_reaper_dabi64_tests native/reaper/tests/test_dabi64.c)
    target_link_libraries(dak_reaper_dabi64_tests PRIVATE dak_reaper_system_abi)
    add_test(NAME dak-reaper-dabi64-runtime COMMAND dak_reaper_dabi64_tests)

    add_executable(dak_system_catalog_tests tests/test_system_catalog.c)
    target_link_libraries(dak_system_catalog_tests PRIVATE dak_reaper_system_abi)
    add_test(NAME dak-system-operation-catalog COMMAND dak_system_catalog_tests)

    add_executable(dak_system_program_tests native/reaper/tests/test_system_programs.c)
    target_link_libraries(dak_system_program_tests PRIVATE dak_reaper_system_abi)
    add_test(NAME dak-system-programs-owner-routing COMMAND dak_system_program_tests)

    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(
            NAME dak-three-system-catalogue-contract
            COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_duck_three_system_programs.py
        )
        add_test(
            NAME dak-rcc-language-matrix-contract
            COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_rcc_language_matrix.py
        )
        add_test(
            NAME dak-rcc-language-matrix-unit
            COMMAND ${Python3_EXECUTABLE} -m unittest discover
                -s ${CMAKE_CURRENT_SOURCE_DIR}/tools/tests
                -p test_rcc_language_matrix.py
        )
    endif()
    add_test(NAME dak-reaper-dabi64-platform COMMAND dak_reaper_dabi64_platform_tests)
dak_add_native_test("dak_reaper_dabi64_desktop_tests" "dak-reaper-dabi64-desktop-abi" "native/reaper/tests/test_dabi64_desktop.c" LINK_LIBRARIES "dak_reaper_system_abi")
dak_add_native_test("dak_reaper_dabi64_process_tests" "dak-reaper-dabi64-process-abi" "native/reaper/tests/test_dabi64_process.c" LINK_LIBRARIES "dak_reaper_system_abi")
dak_add_native_test("dak_kernel_dabi64_frame_tests" "dak-kernel-dabi64-frame-admission" "tests/test_dabi64_frame.c" LINK_LIBRARIES "dak_kernel_dabi64_frame")
dak_add_native_test("dak_pytyliki_x86_64_mmu_tests" "dak-pytyliki-x86-64-mmu-contract" "tests/test_pytyliki_x86_64_mmu_contract.c" LINK_LIBRARIES "dak_pytyliki_x86_64_mmu")
dak_add_native_test("dak_page_table_tests" "dak-page-table-pml4-pml5" "tests/test_page_table.c" LINK_LIBRARIES "dak_kernel_address_space")
dak_add_native_test("dak_x86_address_space_tests" "dak-x86-address-space-pml4-pml5" "tests/test_x86_address_space.c" LINK_LIBRARIES "dak_kernel_address_space")
dak_add_native_test("dak_system_runtime_tests" "dak-system-runtime-contracts" "native/reaper/tests/test_system_runtime.c" LINK_LIBRARIES "dak_system_runtime")

    add_executable(dak_system_programs_tests native/reaper/tests/test_system_programs.c)
    target_link_libraries(dak_system_programs_tests PRIVATE dak_system_programs)
    if(MSVC)
        target_compile_options(dak_system_programs_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_system_programs_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-system-program-catalogue COMMAND dak_system_programs_tests)

    add_executable(dak_boot_info_tests tests/test_boot_info.c)
    target_link_libraries(dak_boot_info_tests PRIVATE dak_boot_info)
    if(MSVC)
        target_compile_options(dak_boot_info_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_boot_info_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-boot-info-contract COMMAND dak_boot_info_tests)


    add_executable(dak_fault_guard_tests tests/test_fault_guard.c)
    target_link_libraries(dak_fault_guard_tests PRIVATE dak_fault_guard)
    set_target_properties(dak_fault_guard_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_fault_guard_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_fault_guard_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_fault_guard_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_fault_guard_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-fault-guard-contracts COMMAND dak_fault_guard_tests)

    add_executable(dak_service_recovery_tests tests/test_service_recovery.c)
    target_link_libraries(dak_service_recovery_tests PRIVATE dak_service_recovery)
    set_target_properties(dak_service_recovery_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_service_recovery_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_service_recovery_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_service_recovery_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_service_recovery_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-service-recovery-contracts COMMAND dak_service_recovery_tests)

    add_executable(dak_semantic_runtime_tests tests/test_semantic_runtime.c)
    target_link_libraries(dak_semantic_runtime_tests PRIVATE dak_semantic_runtime)
    set_target_properties(dak_semantic_runtime_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_semantic_runtime_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_semantic_runtime_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_semantic_runtime_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_semantic_runtime_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-semantic-runtime COMMAND dak_semantic_runtime_tests)

    add_executable(dak_layer_matrix_tests tests/test_layer_matrix.c)
    target_link_libraries(dak_layer_matrix_tests PRIVATE dak_layer_matrix)
    set_target_properties(dak_layer_matrix_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_layer_matrix_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_layer_matrix_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_layer_matrix_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_layer_matrix_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-layer-matrix-contracts COMMAND dak_layer_matrix_tests)

    add_executable(dak_system_pulse_tests tests/test_system_pulse.c)
    target_link_libraries(dak_system_pulse_tests PRIVATE dak_system_pulse)
    set_target_properties(dak_system_pulse_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_system_pulse_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_system_pulse_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_system_pulse_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_system_pulse_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-system-pulse-contracts COMMAND dak_system_pulse_tests)

    add_executable(dak_buddy_allocator_tests tests/test_buddy_allocator.c)
    target_link_libraries(dak_buddy_allocator_tests PRIVATE dak_buddy_allocator)    set_target_properties(dak_buddy_allocator_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_buddy_allocator_tests PRIVATE /W4 /sdl /experimental:c11atomics)
    else()
        target_compile_options(dak_buddy_allocator_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_buddy_allocator_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_buddy_allocator_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-buddy-allocator-host COMMAND dak_buddy_allocator_tests)

    # Keep the evidence matrix and the versioned public catalogue in sync.
    add_executable(dak_language_matrix_consistency_tests
        tests/test_language_matrix_consistency.c
    )
    target_link_libraries(dak_language_matrix_consistency_tests PRIVATE
        dak_layer_matrix
        duck_language_stack
        dak_language_contract
    )
    set_target_properties(dak_language_matrix_consistency_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_language_matrix_consistency_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_language_matrix_consistency_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_language_matrix_consistency_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_language_matrix_consistency_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-language-catalogue-parity
        COMMAND dak_language_matrix_consistency_tests
    )

    add_executable(dak_desktop_core_tests tests/test_desktop_core.c)
    target_link_libraries(dak_desktop_core_tests PRIVATE dak_desktop_core)
    set_target_properties(dak_desktop_core_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_desktop_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_desktop_core_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-desktop-core COMMAND dak_desktop_core_tests)

    add_executable(dak_mora_kernel_shell_tests tests/test_mora_kernel_shell.c)
    target_link_libraries(dak_mora_kernel_shell_tests PRIVATE dak_mora_kernel_shell)
    if(MSVC)
        target_compile_options(dak_frame_allocator_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_frame_allocator_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-frame-allocator COMMAND dak_frame_allocator_tests)

    add_executable(dak_agent_task_queue_tests tests/test_agent_task_queue.c)
    target_link_libraries(dak_agent_task_queue_tests PRIVATE dak_agent_task_queue)
    if(MSVC)
        target_compile_options(dak_agent_task_queue_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_agent_task_queue_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-agent-task-queue COMMAND dak_agent_task_queue_tests)

    add_executable(dak_app_session_tests tests/test_app_session.c)
    target_link_libraries(dak_app_session_tests PRIVATE dak_app_session)
    set_target_properties(dak_app_session_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_app_session_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_app_session_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-kernel-app-sessions COMMAND dak_app_session_tests)

    add_executable(dak_platform_fabric_tests tests/test_platform_fabric.c)
    target_link_libraries(dak_platform_fabric_tests PRIVATE dak_platform_fabric)
    if(MSVC)
        target_compile_options(dak_platform_fabric_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_platform_fabric_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-platform-fabric COMMAND dak_platform_fabric_tests)

    add_executable(dak_bav_evidence_tests native/security/tests/test_bav_evidence.c)
    target_link_libraries(dak_bav_evidence_tests PRIVATE dak_bav_evidence)
    set_target_properties(dak_bav_evidence_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_bav_evidence_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_bav_evidence_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_bav_evidence_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_bav_evidence_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-bav-evidence-contracts COMMAND dak_bav_evidence_tests)

    add_executable(dakos_boot_info_tests tests/test_boot_info.c)
    target_link_libraries(dakos_boot_info_tests PRIVATE dak_boot_info)
    if(MSVC)
        target_compile_options(dakos_boot_info_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dakos_boot_info_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dakos-boot-info-contract COMMAND dakos_boot_info_tests)

    add_executable(dakos_frame_allocator_tests tests/test_frame_allocator.c)
    target_link_libraries(dakos_frame_allocator_tests PRIVATE dak_frame_allocator dak_kernel_invariants)
    if(MSVC)
        target_compile_options(dakos_frame_allocator_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dakos_frame_allocator_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dakos-frame-allocator COMMAND dakos_frame_allocator_tests)

    add_executable(dak_buddy_allocator_tests tests/test_buddy_allocator.c)
    target_link_libraries(dak_buddy_allocator_tests PRIVATE dak_buddy_allocator)
    if(MSVC)
        target_compile_options(dak_buddy_allocator_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_buddy_allocator_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-buddy-allocator COMMAND dak_buddy_allocator_tests)

    if(TARGET dak_kernel_scheduler)
        add_executable(dak_processor_scheduler_tests tests/test_processor_scheduler.c)
        target_link_libraries(dak_processor_scheduler_tests PRIVATE dak_kernel_scheduler)
        target_compile_options(dak_processor_scheduler_tests PRIVATE -Wall -Wextra -Wpedantic)
        add_test(NAME dak-processor-scheduler COMMAND dak_processor_scheduler_tests)

        add_executable(dak_x86_64_context_tests tests/test_x86_64_context.c)
        target_link_libraries(dak_x86_64_context_tests PRIVATE dak_kernel_scheduler)
        target_compile_options(dak_x86_64_context_tests PRIVATE -Wall -Wextra -Wpedantic)
        add_test(NAME dak-x86-64-context COMMAND dak_x86_64_context_tests)
    endif()

    add_executable(dakos_kernel_heap_math_tests tests/test_kernel_heap_math.c)
    target_include_directories(dakos_kernel_heap_math_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    )
    if(MSVC)
        target_compile_options(dakos_kernel_heap_math_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dakos_kernel_heap_math_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME dakos-kernel-heap-math COMMAND dakos_kernel_heap_math_tests)

    add_executable(dakos_idt_tests tests/test_idt.c)
    target_link_libraries(dakos_idt_tests PRIVATE dak_idt)
    target_include_directories(dakos_idt_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/arch/x86_64
    )
    if(MSVC)
        target_compile_options(dak_idt_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_idt_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-idt-contract COMMAND dak_idt_tests)

    add_executable(dak_gdt_tests tests/test_gdt.c)
    target_link_libraries(dak_gdt_tests PRIVATE dak_gdt_descriptor)
    if(MSVC)
        target_compile_options(dak_gdt_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_gdt_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dakos-x86-64-gdt-tss COMMAND dakos_gdt_tests)
    add_executable(dak_installer_tests native/installer/tests/test_installer.c)
    target_link_libraries(dak_installer_tests PRIVATE dak_installer_core)
    set_target_properties(dak_installer_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_installer_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_installer_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-installer-contracts COMMAND dak_installer_tests)
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_installer_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_installer_tests PRIVATE -fsanitize=address,undefined)
    endif()

endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    add_custom_target(dak-boot-iso
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/boot/build-iso.sh"
            --work-dir "${CMAKE_BINARY_DIR}/dakos-boot"
            --output "${CMAKE_BINARY_DIR}/Dak-Stage2-x86_64.iso"
        BYPRODUCTS
            "${CMAKE_BINARY_DIR}/Dak-Stage2-x86_64.iso"
            "${CMAKE_BINARY_DIR}/Dak-Stage2-x86_64.iso.sha256"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
        COMMENT "Building the Dak x86_64 BIOS/UEFI Stage 2 VM ISO"
    )
    # Transitional CMake aliases for older automation.
    add_custom_target(dakos-boot-iso DEPENDS dak-boot-iso)
    add_custom_target(duckos-boot-iso DEPENDS dak-boot-iso)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    add_custom_target(dak-release-iso
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/boot/build-release-iso.sh"
            --work-dir "${CMAKE_BINARY_DIR}/release"
            --output "${CMAKE_BINARY_DIR}/DAK-Release-x86_64.iso"
        BYPRODUCTS
            "${CMAKE_BINARY_DIR}/DAK-Release-x86_64.iso"
            "${CMAKE_BINARY_DIR}/DAK-Release-x86_64.iso.sha256"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
        COMMENT "Building the DAK ecosystem release ISO and testing federated projects"
    )
    # Transitional CMake aliases for older automation.
    add_custom_target(dakos-release-iso DEPENDS dak-release-iso)
    add_custom_target(duckos-release-iso DEPENDS dak-release-iso)
endif()

option(DAK_BUILD_NATIVE_MORA "Build the host-native Mora desktop shell when Qt 6 Widgets is available" ON)
if(DAK_BUILD_NATIVE_MORA)
    if(DAK_APPROVAL_HAS_CXX)

        find_package(Qt6 6.4 COMPONENTS Widgets QUIET)
        if(Qt6_FOUND)
            find_package(Qt6 6.4 COMPONENTS Multimedia QUIET)
            add_executable(dak_mora_native
                mora/native/main.cpp
                mora/native/app_surfaces.cpp
                mora/native/app_surfaces.h
                mora/native/cursor_pack.cpp
                mora/native/cursor_pack.h
                mora/native/reaper_policy.cpp
                mora/native/reaper_policy.h
                mora/native/settings_center.cpp
                mora/native/settings_center.h
                mora/native/cursor_theme.cpp
                mora/native/cursor_theme.h
                foundation/settings_contract.c
                foundation/settings_contract.h
            )
            target_include_directories(dak_mora_native PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/foundation"
            )
            target_link_libraries(dak_mora_native PRIVATE Qt6::Widgets dak_runtime_capability)
            if(TARGET Qt6::Multimedia)
                target_link_libraries(dak_mora_native PRIVATE Qt6::Multimedia)
                target_compile_definitions(dak_mora_native PRIVATE DAK_HAS_QT_MULTIMEDIA=1)
            endif()
            set(DAK_DUCK_FOUNDRY_FONT_DIR
                "${CMAKE_CURRENT_SOURCE_DIR}/design-system/type-foundry/duck-foundry-150/fonts"
            )
            target_compile_definitions(dak_mora_native PRIVATE
                DAK_MORA_CATALOG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/apps.json\"
                DAK_MORA_SYSTEM_CATALOG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/desktop/system-apps.json\"
                DAK_MORA_THEME_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/theme.json\"
                DAK_DESKTOP_CATALOG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/apps.json\"
                DAK_DESKTOP_THEME_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/theme.json\"
                DAK_MORA_SYSTEM_APP_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/dak-system-app.v1.json\"
                DAK_MORA_FONT_DIR=\"${DAK_DUCK_FOUNDRY_FONT_DIR}\"
                DAK_RCC_COMPILER_PATH=\"${CMAKE_C_COMPILER}\"
                DAK_RCC_C_COMPILER_PATH=\"${CMAKE_C_COMPILER}\"
                DAK_RCC_CXX_COMPILER_PATH=\"${CMAKE_CXX_COMPILER}\"
                DAK_RCC_INCLUDE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/include\"
                DAK_RCC_LANGUAGE_MATRIX_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/rcc/language_matrix.v1.json\"
            )
            add_dependencies(dak_mora_native potreby_native)
            if(MSVC)
                target_compile_definitions(dak_mora_native PRIVATE DAK_RCC_COMPILER_MSVC=1)
            endif()
            if(MSVC)
                target_compile_options(dak_desktop_native PRIVATE /W4 /permissive-)
            else()
                target_compile_options(dak_desktop_native PRIVATE -Wall -Wextra -Wpedantic)
            endif()

            install(TARGETS dak_mora_native
                RUNTIME DESTINATION bin
                COMPONENT Runtime
            )
            install(DIRECTORY mora/cursors/
                DESTINATION share/duck/mora/cursors
                COMPONENT Runtime
            )
            install(FILES
                mora/apps.json
                mora/system-modules.v1.json
                mora/theme.json
                mora/dak-system-app.v1.json
                mora/system_app_policy.rpr
                mora/shell_contract.rpr
                mora/experience_shell.rpr
                mora/icon.svg
                DESTINATION share/duck/mora
                COMPONENT Runtime
            )
            install(FILES mora/native/mora_host_policy.rpr
                DESTINATION share/duck/mora/native
                COMPONENT Runtime
            )
            install(FILES federation/repositories.v4.json
                DESTINATION share/duck/federation
                COMPONENT Runtime
            )
            if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/source-portfolio")
                install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/source-portfolio/"
                    DESTINATION share/duck/source-portfolio
                    COMPONENT Runtime
                )
            endif()
            install(FILES
                mora/native/install_windows.ps1
                mora/native/uninstall_windows.ps1
                mora/native/install_linux.sh
                mora/native/uninstall_linux.sh
                DESTINATION .
                COMPONENT Runtime
            )
            if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/source-portfolio/Reaper/reaper/__main__.py")
                install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/source-portfolio/Reaper/reaper/"
                    DESTINATION share/duck/reaper/reaper
                    COMPONENT Runtime
                    PATTERN "__pycache__" EXCLUDE
                    PATTERN "*.pyc" EXCLUDE
                )
            endif()

            if(BUILD_TESTING)
                add_executable(dak_rcc_usage_journal_tests
                    mora/native/rcc_usage_journal.cpp
                    mora/native/tests/test_rcc_usage_journal.cpp
                )
                target_link_libraries(dak_rcc_usage_journal_tests PRIVATE Qt6::Core)
                set_target_properties(dak_rcc_usage_journal_tests PROPERTIES
                    CXX_STANDARD 17
                    CXX_STANDARD_REQUIRED ON
                    CXX_EXTENSIONS OFF
                )
                add_test(NAME dak-rcc-usage-journal COMMAND dak_rcc_usage_journal_tests)

                add_test(
                    NAME dak-native-desktop-smoke
                    COMMAND dak_desktop_native --self-test
                )
                set_tests_properties(dak-native-desktop-smoke PROPERTIES
                    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                )

                add_executable(dak_mora_cursor_theme_tests
                    tests/test_mora_cursor_theme.cpp
                    mora/native/cursor_theme.cpp
                    mora/native/cursor_theme.h
                )
                target_include_directories(dak_mora_cursor_theme_tests PRIVATE
                    "${CMAKE_CURRENT_SOURCE_DIR}/mora/native"
                )
                target_link_libraries(dak_mora_cursor_theme_tests PRIVATE Qt6::Widgets)
                add_test(
                    NAME dak-mora-cursor-theme
                    COMMAND dak_mora_cursor_theme_tests
                )
                set_tests_properties(dak-mora-cursor-theme PROPERTIES
                    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                )

                add_executable(dak_mora_app_surfaces_tests
                    tests/test_mora_app_surfaces.cpp
                    mora/native/app_surfaces.cpp
                    mora/native/app_surfaces.h
                    mora/native/reaper_policy.cpp
                    mora/native/reaper_policy.h
                )
                target_include_directories(dak_mora_app_surfaces_tests PRIVATE
                    "${CMAKE_CURRENT_SOURCE_DIR}/mora/native"
                )
                target_link_libraries(dak_mora_app_surfaces_tests PRIVATE Qt6::Widgets)
                if(TARGET Qt6::Multimedia)
                    target_link_libraries(dak_mora_app_surfaces_tests PRIVATE Qt6::Multimedia)
                    target_compile_definitions(dak_mora_app_surfaces_tests PRIVATE DAK_HAS_QT_MULTIMEDIA=1)
                endif()
                add_test(NAME dak-mora-app-surfaces COMMAND dak_mora_app_surfaces_tests)
                set_tests_properties(dak-mora-app-surfaces PROPERTIES
                    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                )
            endif()
        else()
            message(STATUS "Qt 6 Widgets was not found; the optional native Mora target is skipped.")
        endif()
    else()
        message(STATUS "No C++ compiler was found; the optional native Mora target is skipped.")
    endif()
endif()

# Reaper-authored Mora host policy is tested independently of Qt availability.
find_package(Python3 3.10 COMPONENTS Interpreter QUIET)
if(BUILD_TESTING AND Python3_Interpreter_FOUND
    AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/source-portfolio/Reaper/reaper/__main__.py")
    add_test(
        NAME dak-mora-reaper-policy
        COMMAND "${Python3_EXECUTABLE}" -m reaper
            "${CMAKE_CURRENT_SOURCE_DIR}/mora/native/mora_host_policy_checks.rpr"
    )
    set_tests_properties(dak-mora-reaper-policy PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/source-portfolio/Reaper"
    )
    add_test(
        NAME dak-system-application-catalogue
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_dak_system_app.py"
    )
endif()

# Host-testable C17 epoch/rollback workbench; Win32 UI is built only on Windows.
add_subdirectory(src/dak_upgrade)


# DAK Sovereign System Layer: shared catalogue/admission contract.
# The same allocation-free core is linked into the bootable Stage 1 image.
add_library(dak_sovereign_system_layer STATIC
    foundation/system_layer.c
    include/dak/system_layer.h
)
target_include_directories(dak_sovereign_system_layer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(dak_sovereign_system_layer PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_sovereign_system_layer PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_sovereign_system_layer PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_sovereign_system_layer_tests
        tests/test_system_layer.c
    )
    target_link_libraries(dak_sovereign_system_layer_tests PRIVATE
        dak_sovereign_system_layer
    )
    if(MSVC)
        target_compile_options(dak_sovereign_system_layer_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_sovereign_system_layer_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(
        NAME dak-sovereign-system-layer-c11
        COMMAND dak_sovereign_system_layer_tests
    )
endif()

install(FILES
    kernel/sovereign_system_layer.rpr
    catalogs/dak-sovereign-system-layer.v1.json
    DESTINATION share/dak/system
)

if(BUILD_TESTING AND Python3_Interpreter_FOUND
    AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/projects/reaper/reaper/__main__.py")
    add_test(
        NAME dak-sovereign-system-layer-reaper
        COMMAND "${Python3_EXECUTABLE}" -m reaper
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/reaper/sovereign_system_layer_tests.rpr"
    )
    set_tests_properties(dak-sovereign-system-layer-reaper PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/projects/reaper"
    )
    add_test(
        NAME dak-sovereign-kernel-omega-reaper
        COMMAND "${Python3_EXECUTABLE}" -m reaper
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/reaper/sovereign_kernel_omega_tests.rpr"
    )
    set_tests_properties(dak-sovereign-kernel-omega-reaper PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/projects/reaper"
    )
endif()

# Optional Zig guard for physical extents before a page-table leaf is installed.
option(DAK_ENABLE_ZIG_NATIVE_ABI "Use the opt-in Zig physical-range validator in Duck's page-table mapping path" OFF)
set(DAK_ZIG_TARGET "" CACHE STRING "Zig target triple matching the active CMake toolchain (optional)")
if(DAK_ENABLE_ZIG_NATIVE_ABI)
    find_program(DAK_ZIG_EXECUTABLE NAMES zig)
    if(NOT DAK_ZIG_EXECUTABLE)
        message(FATAL_ERROR "DAK_ENABLE_ZIG_NATIVE_ABI requires Zig 0.17.1 or newer on PATH")
    endif()
    if(CMAKE_CROSSCOMPILING AND DAK_ZIG_TARGET STREQUAL "")
        message(FATAL_ERROR "Set DAK_ZIG_TARGET when enabling Zig for a cross-compiled build")
    endif()
    set(DAK_ZIG_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/zig-native")
    if(WIN32)
        set(DAK_ZIG_ARCHIVE "${DAK_ZIG_PREFIX}/lib/ivhs_duck_zig.lib")
    else()
        set(DAK_ZIG_ARCHIVE "${DAK_ZIG_PREFIX}/lib/libivhs_duck_zig.a")
    endif()
    set(DAK_ZIG_BUILD_ARGUMENTS --prefix "${DAK_ZIG_PREFIX}")
    if(NOT DAK_ZIG_TARGET STREQUAL "")
        list(APPEND DAK_ZIG_BUILD_ARGUMENTS "-Dtarget=${DAK_ZIG_TARGET}")
    endif()
    add_custom_command(
        OUTPUT "${DAK_ZIG_ARCHIVE}"
        COMMAND "${DAK_ZIG_EXECUTABLE}" fmt --check build.zig src/root.zig
        COMMAND "${DAK_ZIG_EXECUTABLE}" build test --summary all
        COMMAND "${DAK_ZIG_EXECUTABLE}" build ${DAK_ZIG_BUILD_ARGUMENTS} --summary all
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/zig"
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/zig/build.zig"
            "${CMAKE_CURRENT_SOURCE_DIR}/zig/src/root.zig"
        VERBATIM
    )
    add_custom_target(dak_zig_native_abi_build DEPENDS "${DAK_ZIG_ARCHIVE}")
    add_library(dak_zig_native_abi STATIC IMPORTED GLOBAL)
    set_target_properties(dak_zig_native_abi PROPERTIES
        IMPORTED_LOCATION "${DAK_ZIG_ARCHIVE}"
        INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/zig/include"
    )
    add_dependencies(dak_kernel_address_space dak_zig_native_abi_build)
    target_include_directories(dak_kernel_address_space PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/zig/include")
    target_compile_definitions(dak_kernel_address_space PRIVATE DAK_USE_ZIG_PHYSICAL_RANGE_ABI=1)
    target_link_libraries(dak_kernel_address_space PUBLIC dak_zig_native_abi)
    if(BUILD_TESTING)
        add_executable(dak-zig-abi-tests zig/tests/c_abi_smoke.c)
        target_include_directories(dak-zig-abi-tests PRIVATE zig/include)
        target_link_libraries(dak-zig-abi-tests PRIVATE dak_zig_native_abi)
        add_dependencies(dak-zig-abi-tests dak_zig_native_abi_build)
        add_test(NAME duck-zig-physical-range-c-abi COMMAND dak-zig-abi-tests)
    endif()
endif()
