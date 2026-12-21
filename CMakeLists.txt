cmake_minimum_required(VERSION 3.21)
project(DAKFoundation VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DAK_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

# Each low-level contract has one owning target. The compatibility umbrella
# below composes these libraries without compiling their sources a second time.
add_library(dak_boot_info STATIC
    foundation/boot_info.c
    foundation/boot_info.h
)
target_include_directories(dak_boot_info PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/foundation)

add_library(dak_text_console STATIC
    kernel/console/text_console.c
    kernel/console/text_console.h
)
target_include_directories(dak_text_console PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/console
)

add_library(dak_framebuffer_console STATIC
    kernel/console/framebuffer_console.c
    kernel/console/framebuffer_console.h
)
target_include_directories(dak_framebuffer_console PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/console
)
target_link_libraries(dak_framebuffer_console PUBLIC dak_text_console)

add_library(dak_mora_kernel_shell STATIC
    kernel/graphics/mora_kernel_shell.c
    kernel/graphics/mora_kernel_shell.h
)
target_include_directories(dak_mora_kernel_shell PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/graphics
)
set_target_properties(dak_mora_kernel_shell PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

add_library(dak_kernel_invariants STATIC
    kernel/core/invariants.c
    kernel/core/invariants.h
)
target_include_directories(dak_kernel_invariants PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)

# Architecture-neutral CPU inventory and extensible feature catalogue.
add_library(dak_cpu_model STATIC
    kernel/arch/common/cpu_model.c
    kernel/arch/common/cpu_model.h
)
target_include_directories(dak_cpu_model PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/arch/common
)
set_target_properties(dak_cpu_model PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_cpu_model PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_cpu_model PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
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

add_library(dak_page_table STATIC
    foundation/page_table.c
    foundation/page_table.h
)
target_include_directories(dak_page_table PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_page_table PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

add_library(dak_idt STATIC
    foundation/idt.c
    foundation/idt.h
)
target_include_directories(dak_idt PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/foundation)

add_library(dak_gdt_descriptor STATIC
    foundation/gdt_descriptor.c
    foundation/gdt_descriptor.h
)
target_include_directories(dak_gdt_descriptor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)

add_library(dak_event_journal STATIC
    foundation/event_journal.c
    foundation/event_journal.h
)
target_include_directories(dak_event_journal PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)

# Bounded host-testable foundations; deliberately not linked into the freestanding kernel.
add_library(dak_phantom_mesh STATIC foundation/phantom_mesh.c foundation/phantom_mesh.h)
add_library(dak_crypto_fabric STATIC foundation/crypto_fabric.c foundation/crypto_fabric.h)
add_library(dak_splinter STATIC foundation/splinter.c foundation/splinter.h)
add_library(dak_power_governor STATIC foundation/power_governor.c foundation/power_governor.h)
foreach(target dak_phantom_mesh dak_crypto_fabric dak_splinter dak_power_governor)
    target_include_directories(${target} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/foundation)
endforeach()

# Bounded, heap-free kernel authority ledger; also linked into the Stage 1 image.
add_library(dak_capability_ledger STATIC
    kernel/core/capability_ledger.c
    kernel/core/capability_ledger.h
    kernel/core/effect_policy.c
    kernel/core/effect_policy.h
)
target_include_directories(dak_noo_lan_policy PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_noo_lan_policy PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# DAK-owned privileged platform operation broker, backed by the capability ledger.
add_library(dak_platform_fabric STATIC
    kernel/platform/platform_fabric.c
    kernel/platform/platform_fabric.h
)
target_include_directories(dak_platform_fabric PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/platform
)
target_link_libraries(dak_platform_fabric PUBLIC dak_capability_ledger)
set_target_properties(dak_platform_fabric PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# Bounded, generation-safe lifecycle control plane for kernel-owned app sessions.
add_library(dak_app_session STATIC
    kernel/core/app_session.c
    kernel/core/app_session.h
)
target_include_directories(dak_app_session PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
set_target_properties(dak_app_session PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# Host-testable visual contract for the shared Mora semantic palette.
add_library(dak_mora_theme_contract STATIC
    foundation/mora_theme_contract.c
    foundation/mora_theme_contract.h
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


# Bounded, host-side panel geometry for the DAK Mora desktop shell.
add_library(dak_mora_layout_contract STATIC
    foundation/mora_layout_contract.c
    foundation/mora_layout_contract.h
)
target_include_directories(dak_mora_layout_contract PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_mora_layout_contract PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_mora_layout_contract PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_mora_layout_contract PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Keep the established umbrella names as interface-only compatibility aliases.
add_library(dak_interrupt_tables INTERFACE)
target_include_directories(dak_interrupt_tables INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
target_link_libraries(dak_interrupt_tables INTERFACE
    dak_idt
    dak_gdt_descriptor
)

add_library(dak_boot_contract INTERFACE)
add_library(duckos_boot_contract ALIAS dak_boot_contract)
add_library(dakos_boot_contract ALIAS dak_boot_contract)
target_include_directories(dak_boot_contract INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/platform
)
target_link_libraries(dak_boot_contract INTERFACE
    dak_boot_info
    dak_frame_allocator
    dak_address_fabric
    dak_page_table
    dak_x86_address_space
    dak_kernel_invariants
    dak_interrupt_tables
    dak_event_journal
    dak_capability_ledger
    dak_app_session
    dak_mora_theme_contract
    dak_page_table
)

if(TARGET dak_syscall_dispatch)
    target_link_libraries(dak_boot_contract INTERFACE dak_syscall_dispatch)
endif()

foreach(target
    dak_boot_info
    dak_text_console
    dak_framebuffer_console
    dak_mora_kernel_shell
    dak_kernel_invariants
    dak_capability_ledger
    dak_frame_allocator
    dak_address_fabric
    dak_page_table
    dak_x86_address_space
    dak_idt
    dak_gdt_descriptor
    dak_event_journal
    dak_phantom_mesh
    dak_crypto_fabric
    dak_splinter
    dak_power_governor
    dak_capability_ledger
    dak_page_table
)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /sdl)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endforeach()

add_library(dak_desktop_input STATIC
    foundation/desktop_input.c
    foundation/desktop_input.h
)
target_include_directories(dak_desktop_input PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_desktop_input PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_desktop_input PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_desktop_input PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(duckos_desktop_ipc STATIC
    foundation/desktop_ipc.c
    foundation/desktop_ipc.h
)
# Keep the historic target name as a compatibility surface. The implementation
# now consumes the DAK-owned DABI64 system catalogue and validators.
add_library(dak_system_ipc ALIAS duckos_desktop_ipc)
target_include_directories(duckos_desktop_ipc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include
)
set_target_properties(duckos_desktop_ipc PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(duckos_desktop_ipc PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_desktop_ipc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(DAK_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        foreach(target
            dak_boot_info
            dak_mora_kernel_shell
            dak_kernel_invariants
            dak_capability_ledger
            dak_frame_allocator
            dak_address_fabric
            dak_page_table
            dak_x86_address_space
            dak_idt
            dak_gdt_descriptor
            dak_event_journal
            dak_phantom_mesh
            dak_crypto_fabric
            dak_splinter
            dak_power_governor
            dak_capability_ledger
            dak_app_session
        )
            target_compile_options(${target} PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(${target} INTERFACE
                -fsanitize=address,undefined
            )
        endforeach()
    else()
        message(FATAL_ERROR "DAK_ENABLE_SANITIZERS requires GCC or Clang")
    endif()
endif()



# DAK-owned copies of Reaper-origin operating-system ABI and service runtime.
add_library(dak_reaper_system_abi STATIC
    native/reaper/src/system.c
    native/reaper/src/dabi64.c
    native/reaper/src/dabi64_desktop.c
    native/reaper/src/dabi64_process.c
)
target_include_directories(dak_reaper_system_abi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include)
set_target_properties(dak_reaper_system_abi PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_reaper_system_abi PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_reaper_system_abi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(dak_system_runtime STATIC native/reaper/src/system_runtime.c)
target_include_directories(dak_system_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include)
set_target_properties(dak_system_runtime PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_system_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_system_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Bounded host-side CPU neural operators. This library is deliberately not
# linked into the freestanding kernel image.
add_library(dak_neuro_runtime STATIC native/reaper/src/neuro_runtime.c)
target_include_directories(dak_neuro_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include)
set_target_properties(dak_neuro_runtime PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(UNIX)
    target_link_libraries(dak_neuro_runtime PUBLIC m)
endif()
if(MSVC)
    target_compile_options(dak_neuro_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_neuro_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    target_compile_options(dak_neuro_runtime PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_neuro_runtime INTERFACE -fsanitize=address,undefined)
endif()



# The compiler itself remains owned by Reaper. DAK links its pinned toolchain
# only to build and qualify the DAK-owned target backends copied above.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/ecosystem/Reaper/CMakeLists.txt")
    set(REAPER_BUILD_TESTS OFF CACHE BOOL "Do not duplicate the Reaper test suite inside DAK" FORCE)
    add_subdirectory(ecosystem/Reaper reaper-toolchain-build EXCLUDE_FROM_ALL)

    add_library(dak_reaper_dabi64_codegen STATIC
        native/reaper/src/dabi64_program.c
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



# DAK-owned Kavun visual web-search core. The host supplies HTTP and credentials.
add_library(dak_kavun_photo_search STATIC
    src/kavun_photo_search.c
    include/dak/kavun/photo_search.h
)
target_include_directories(dak_kavun_photo_search PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(dak_kavun_photo_search PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_kavun_photo_search PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kavun_photo_search PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_kavun_photo_search PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_kavun_photo_search INTERFACE -fsanitize=address,undefined)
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
    include/dak/game/engine.h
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

# DAK universal native driver binding core (freestanding-safe C11).
add_library(dak_driver_core STATIC
    kernel/drivers/device.c
    kernel/drivers/device.h
)
target_include_directories(dak_driver_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers
)
set_target_properties(dak_driver_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_driver_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_driver_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_driver_core PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_driver_core INTERFACE -fsanitize=address,undefined)
endif()

# Host-testable ownership services for MMIO mappings, DMA buffers and IRQ routes.
add_library(dak_hw_resources_core STATIC
    kernel/drivers/hw_resources.c
    kernel/drivers/hw_resources.h
)
target_include_directories(dak_hw_resources_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers
)
set_target_properties(dak_hw_resources_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_hw_resources_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_hw_resources_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# PCI class catalogue and bounded USB/xHCI descriptor validation.
add_library(dak_device_classes_core STATIC
    kernel/drivers/device_classes.c
    kernel/drivers/device_classes.h
)
target_include_directories(dak_device_classes_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers
)
set_target_properties(dak_device_classes_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_device_classes_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_device_classes_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Host-testable SMBIOS and flattened Device Tree inventory parsers.
add_library(dak_firmware_inventory_core STATIC
    kernel/drivers/firmware_inventory.c
    kernel/drivers/firmware_inventory.h
)
target_include_directories(dak_firmware_inventory_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers
)
set_target_properties(dak_firmware_inventory_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_firmware_inventory_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_firmware_inventory_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Cross-architecture capability profiles; non-x86 profiles are contracts only.
add_library(dak_platform_arch_core STATIC
    kernel/drivers/platform_arch.c
    kernel/drivers/platform_arch.h
)
target_include_directories(dak_platform_arch_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers
)
set_target_properties(dak_platform_arch_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_platform_arch_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_platform_arch_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Signed driver-package compatibility, staged activation and rollback policy.
add_library(dak_driver_package_core STATIC
    kernel/drivers/driver_package.c
    kernel/drivers/driver_package.h
)
target_include_directories(dak_driver_package_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers
)
target_link_libraries(dak_driver_package_core PUBLIC dak_driver_core dak_platform_arch_core)
set_target_properties(dak_driver_package_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_driver_package_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_driver_package_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# ACPI MADT inventory for Local APIC, x2APIC, IOAPIC and IRQ overrides.
add_library(dak_acpi_madt_core STATIC
    kernel/drivers/acpi_madt.c
    kernel/drivers/acpi_madt.h
)
target_include_directories(dak_acpi_madt_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers
)
set_target_properties(dak_acpi_madt_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_acpi_madt_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_acpi_madt_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Host-testable ACPI RSDP/XSDT/MCFG parser. Physical table access is injected.
add_library(dak_acpi_mcfg_core STATIC
    kernel/drivers/acpi_mcfg.c
    kernel/drivers/acpi_mcfg.h
)
target_include_directories(dak_acpi_mcfg_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers
)
set_target_properties(dak_acpi_mcfg_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_acpi_mcfg_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_acpi_mcfg_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Host-testable PCI BDF enumeration and driver binding; privileged config I/O
# is kept in the freestanding x86_64-only boot source graph.
add_library(dak_pci_core STATIC
    kernel/drivers/pci.c
    kernel/drivers/pci.h
)
target_include_directories(dak_pci_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/drivers
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
target_link_libraries(dak_pci_core PUBLIC dak_driver_core)
set_target_properties(dak_pci_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_pci_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_pci_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_pci_core PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_pci_core INTERFACE -fsanitize=address,undefined)
endif()

# DAK-owned processor control plane migrated from Reaper.
add_library(dak_processor_control STATIC
    native/processor_control/processor_control.c
    native/processor_control/placement_policy.c
)
target_include_directories(dak_processor_control PUBLIC native/processor_control/include)
set_target_properties(dak_processor_control PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_processor_control PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_processor_control PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Host-testable system-wide hardware telemetry and resource policy (C11).
add_library(dak_system_fabric STATIC
    native/system_fabric/system_fabric.c
)
target_include_directories(dak_system_fabric PUBLIC
    native/system_fabric/include
)
set_target_properties(dak_system_fabric PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_system_fabric PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_system_fabric PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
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

# DAK-owned regenerative capacitor-energy recovery supervisor.
# This host-testable core returns bounded current setpoints; it does not drive hardware.
add_library(dak_energy_recovery STATIC
    native/energy_recovery/energy_recovery.c
    native/energy_recovery/include/dak/energy_recovery.h
)
target_include_directories(dak_energy_recovery PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/native/energy_recovery/include
)
set_target_properties(dak_energy_recovery PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_energy_recovery PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_energy_recovery PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_energy_recovery PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_energy_recovery INTERFACE -fsanitize=address,undefined)
endif()

include(CTest)

# Gaming placement and energy measurement primitives (C11).
add_subdirectory(native/gaming)

# Kernel scheduler with topology-sized CPU sets and sparse logical-ID mapping.
add_subdirectory(kernel/processor)

# Native DAK Atomic Update & Recovery core (host-testable C11 policy engine).
add_subdirectory(aur)

if(BUILD_TESTING)

    add_executable(dak_address_fabric_tests tests/test_dak_address_fabric.c)
    target_link_libraries(dak_address_fabric_tests PRIVATE dak_address_fabric)
    set_target_properties(dak_address_fabric_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_address_fabric_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_address_fabric_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_address_fabric_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_address_fabric_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-address-fabric-128-level COMMAND dak_address_fabric_tests)

    add_executable(dak_page_table_tests tests/test_page_table.c)
    target_link_libraries(dak_page_table_tests PRIVATE dak_page_table)
    set_target_properties(dak_page_table_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_page_table_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_page_table_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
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
        foreach(target dak_page_table_tests dak_x86_address_space_tests)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endforeach()
    endif()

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

    add_executable(dak_game_hope_you_rise_bridge_tests
        tests/test_game_hope_you_rise_bridge.c
    )
    target_link_libraries(dak_game_hope_you_rise_bridge_tests
        PRIVATE dak_game_hope_you_rise_bridge
    )
    set_target_properties(dak_game_hope_you_rise_bridge_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_game_hope_you_rise_bridge_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_game_hope_you_rise_bridge_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_hope_you_rise_bridge_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_game_hope_you_rise_bridge_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-game-hope-you-rise-bridge
        COMMAND dak_game_hope_you_rise_bridge_tests
    )

    add_executable(dak_game_runtime_services_tests tests/test_game_runtime_services.c)
    target_link_libraries(dak_game_runtime_services_tests PRIVATE dak_game_runtime_services)
    set_target_properties(dak_game_runtime_services_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_game_runtime_services_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_game_runtime_services_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_runtime_services_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_game_runtime_services_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-game-runtime-services COMMAND dak_game_runtime_services_tests)

    add_executable(dak_game_scene_tests tests/test_game_scene.c)
    target_link_libraries(dak_game_scene_tests PRIVATE dak_game_runtime_services)
    set_target_properties(dak_game_scene_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_game_scene_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_game_scene_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_scene_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_game_scene_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-game-scene COMMAND dak_game_scene_tests)

    add_executable(dak_game_input_router_tests tests/test_game_input_router.c)
    target_link_libraries(dak_game_input_router_tests PRIVATE dak_game_runtime_services)
    set_target_properties(dak_game_input_router_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_game_input_router_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_game_input_router_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_input_router_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_game_input_router_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-game-input-router COMMAND dak_game_input_router_tests)

    add_executable(dak_game_network_tests tests/test_game_network.c)
    target_link_libraries(dak_game_network_tests PRIVATE dak_game_runtime_services)
    set_target_properties(dak_game_network_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_game_network_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_game_network_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_network_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_game_network_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-game-network COMMAND dak_game_network_tests)

    add_executable(dak_game_editor_tests tests/test_game_editor.c)
    target_link_libraries(dak_game_editor_tests PRIVATE dak_game_runtime_services)
    set_target_properties(dak_game_editor_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_game_editor_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_game_editor_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_editor_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_game_editor_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-game-editor-model COMMAND dak_game_editor_tests)

    add_executable(dak_game_animation_tests tests/test_game_animation.c)
    target_link_libraries(dak_game_animation_tests PRIVATE dak_game_runtime_services)
    set_target_properties(dak_game_animation_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_game_animation_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_game_animation_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_animation_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_game_animation_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-game-animation COMMAND dak_game_animation_tests)

    add_executable(dak_processor_control_tests native/processor_control/tests/test_processor_control.c)
    target_link_libraries(dak_processor_control_tests PRIVATE dak_processor_control)
    add_test(NAME dak-processor-control-contracts COMMAND dak_processor_control_tests)
    add_executable(dak_system_fabric_tests
        native/system_fabric/tests/test_system_fabric.c
    )
    target_link_libraries(dak_system_fabric_tests PRIVATE dak_system_fabric)
    set_target_properties(dak_system_fabric_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_system_fabric_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_system_fabric_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-system-fabric-contracts COMMAND dak_system_fabric_tests)


    add_executable(dak_neuro_hardware_tests tests/test_neuro_hardware.c)
    target_link_libraries(dak_neuro_hardware_tests PRIVATE dak_neuro_hardware)
    set_target_properties(dak_neuro_hardware_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_neuro_hardware_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_neuro_hardware_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_neuro_hardware_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_neuro_hardware_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-neuro-hardware-contracts COMMAND dak_neuro_hardware_tests)

    add_executable(dak_processor_placement_tests
        native/processor_control/tests/test_placement_policy.c
    )
    target_link_libraries(dak_processor_placement_tests PRIVATE dak_processor_control)
    set_target_properties(dak_processor_placement_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_processor_placement_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_processor_placement_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_processor_placement_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_processor_placement_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(
        NAME dak-processor-heterogeneous-placement
        COMMAND dak_processor_placement_tests
    )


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
        add_executable(dak_reaper_dabi64_program_tests native/reaper/tests/test_dabi64_program.c)
        target_link_libraries(dak_reaper_dabi64_program_tests PRIVATE dak_reaper_dabi64_codegen reaper_core)
        add_test(NAME dak-reaper-dabi64-program-runtime COMMAND dak_reaper_dabi64_program_tests)

        add_executable(dak_reaper_codegen_tests native/reaper/tests/test_dak_codegen.c)
        target_link_libraries(dak_reaper_codegen_tests PRIVATE dak_reaper_dabi64_codegen reaper_core)
        add_test(NAME dak-reaper-dabi64-codegen COMMAND dak_reaper_codegen_tests)
    endif()


    # Test the imported DAK-owned Reaper ABI and system-service implementation.
    add_executable(dak_reaper_dabi64_tests native/reaper/tests/test_dabi64.c)
    target_link_libraries(dak_reaper_dabi64_tests PRIVATE dak_reaper_system_abi)
    add_test(NAME dak-reaper-dabi64-runtime COMMAND dak_reaper_dabi64_tests)

    add_executable(dak_reaper_dabi64_desktop_tests native/reaper/tests/test_dabi64_desktop.c)
    target_link_libraries(dak_reaper_dabi64_desktop_tests PRIVATE dak_reaper_system_abi)
    add_test(NAME dak-reaper-dabi64-desktop-abi COMMAND dak_reaper_dabi64_desktop_tests)

    add_executable(dak_reaper_dabi64_process_tests native/reaper/tests/test_dabi64_process.c)
    target_link_libraries(dak_reaper_dabi64_process_tests PRIVATE dak_reaper_system_abi)
    add_test(NAME dak-reaper-dabi64-process-abi COMMAND dak_reaper_dabi64_process_tests)

    add_executable(dak_system_runtime_tests native/reaper/tests/test_system_runtime.c)
    target_link_libraries(dak_system_runtime_tests PRIVATE dak_system_runtime)
    add_test(NAME dak-system-runtime-contracts COMMAND dak_system_runtime_tests)

    add_executable(dak_page_table_tests tests/test_page_table.c)
    target_link_libraries(dak_page_table_tests PRIVATE dak_page_table)
    if(MSVC)
        target_compile_options(dak_page_table_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_page_table_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_page_table_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_page_table_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-x86-64-page-table-four-and-five-level COMMAND dak_page_table_tests)

    add_executable(dak_event_journal_tests tests/test_event_journal.c)
    target_link_libraries(dak_event_journal_tests PRIVATE dak_event_journal)
    if(MSVC)
        target_compile_options(dak_reaper_affect_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_reaper_affect_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_reaper_affect_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_reaper_affect_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-reaper-affect-contracts COMMAND dak_reaper_affect_tests)

    add_executable(dak_syscall_policy_tests tests/test_syscall_policy.c)
    target_link_libraries(dak_syscall_policy_tests PRIVATE dak_syscall_policy)
    set_target_properties(dak_syscall_policy_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_syscall_policy_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_syscall_policy_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-syscall-policy-v1 COMMAND dak_syscall_policy_tests)

    add_executable(dak_systems_platform_tests tests/test_systems_platform.c)
    target_link_libraries(dak_systems_platform_tests PRIVATE dak_systems_platform)
    set_target_properties(dak_systems_platform_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_systems_platform_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_systems_platform_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-systems-platform-native COMMAND dak_systems_platform_tests)

    add_executable(dak_framebuffer_compositor_tests
        tests/test_framebuffer_compositor.c
    )
    target_link_libraries(dak_framebuffer_compositor_tests PRIVATE
        dak_framebuffer_compositor
    )
    set_target_properties(dak_framebuffer_compositor_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_framebuffer_compositor_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_framebuffer_compositor_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-framebuffer-compositor-fallback COMMAND dak_framebuffer_compositor_tests)

    add_executable(dak_capability_ledger_tests tests/test_capability_ledger.c)
    target_link_libraries(dak_capability_ledger_tests PRIVATE dak_capability_ledger)
    if(MSVC)
        target_compile_options(dak_platform_fabric_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_platform_fabric_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-platform-fabric COMMAND dak_platform_fabric_tests)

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

    add_executable(dakos_boot_info_tests tests/test_boot_info.c)
    target_link_libraries(dakos_boot_info_tests PRIVATE dak_boot_info)
    if(MSVC)
        target_compile_options(dakos_boot_info_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dakos_boot_info_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dakos-boot-info-contract COMMAND dakos_boot_info_tests)

    add_executable(dakos_frame_allocator_tests tests/test_frame_allocator.c)
    target_link_libraries(dakos_frame_allocator_tests PRIVATE dak_frame_allocator)
    if(MSVC)
        target_compile_options(dakos_frame_allocator_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dakos_frame_allocator_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dakos-frame-allocator COMMAND dakos_frame_allocator_tests)

    add_executable(dakos_idt_tests tests/test_idt.c)
    target_link_libraries(dakos_idt_tests PRIVATE dak_idt)
    target_include_directories(dakos_idt_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/arch/x86_64
    )
    if(MSVC)
        target_compile_options(dakos_idt_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dakos_idt_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dakos-idt-contract COMMAND dakos_idt_tests)

    add_executable(dakos_gdt_tests tests/test_gdt.c)
    target_link_libraries(dakos_gdt_tests PRIVATE dak_gdt_descriptor)
    if(MSVC)
        target_compile_options(dakos_gdt_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dakos_gdt_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dakos-x86-64-gdt-tss COMMAND dakos_gdt_tests)

    add_executable(dak_neuro_policy_tests tests/test_neuro_policy.c)
    target_link_libraries(dak_neuro_policy_tests PRIVATE dak_neuro_policy)
    set_target_properties(dak_neuro_policy_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_neuro_policy_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_neuro_policy_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_neuro_policy_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_neuro_policy_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-neuro-policy-contracts COMMAND dak_neuro_policy_tests)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    add_custom_target(dakos-boot-iso
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/boot/build-iso.sh"
            --work-dir "${CMAKE_BINARY_DIR}/dakos-boot"
            --output "${CMAKE_BINARY_DIR}/Dak-Stage1-x86_64.iso"
        BYPRODUCTS
            "${CMAKE_BINARY_DIR}/Dak-Stage1-x86_64.iso"
            "${CMAKE_BINARY_DIR}/Dak-Stage1-x86_64.iso.sha256"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
        COMMENT "Building the Dak x86_64 BIOS/UEFI stage-1 ISO"
    )
    # Preserve historic target names while the canonical owner is dakos-boot-iso.
    add_custom_target(dak-boot-iso DEPENDS dakos-boot-iso)
    add_custom_target(duckos-boot-iso DEPENDS dakos-boot-iso)
endif()


if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    add_custom_target(dakos-release-iso
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/boot/build-release-iso.sh"
            --work-dir "${CMAKE_BINARY_DIR}/release"
            --output "${CMAKE_BINARY_DIR}/Dak-Release-x86_64.iso"
        BYPRODUCTS
            "${CMAKE_BINARY_DIR}/Dak-Release-x86_64.iso"
            "${CMAKE_BINARY_DIR}/Dak-Release-x86_64.iso.sha256"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
        COMMENT "Building the Dak ecosystem release ISO and testing federated projects"
    )
    # Compatibility aliases; the canonical owner is dakos-release-iso.
    add_custom_target(dak-release-iso DEPENDS dakos-release-iso)
    add_custom_target(duckos-release-iso DEPENDS dakos-release-iso)
endif()

option(DAK_BUILD_NATIVE_MORA "Build the host-native Mora desktop shell when Qt 6 Widgets is available" ON)
if(DAK_BUILD_NATIVE_MORA)
    include(CheckLanguage)
    check_language(CXX)
    if(CMAKE_CXX_COMPILER)
        enable_language(CXX)
        set(CMAKE_CXX_STANDARD 17)
        set(CMAKE_CXX_STANDARD_REQUIRED ON)
        set(CMAKE_CXX_EXTENSIONS OFF)

        find_package(Qt6 6.4 COMPONENTS Widgets QUIET)
        if(Qt6_FOUND)
            add_executable(dak_mora_native
                mora/native/main.cpp
            )
            target_link_libraries(dak_mora_native PRIVATE Qt6::Widgets)
            target_compile_definitions(dak_mora_native PRIVATE
                DAK_MORA_CATALOG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/apps.json\"
                DAK_MORA_THEME_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/theme.json\"
            )
            if(MSVC)
                target_compile_options(dak_mora_native PRIVATE /W4 /permissive-)
            else()
                target_compile_options(dak_mora_native PRIVATE -Wall -Wextra -Wpedantic)
            endif()

            if(BUILD_TESTING)
                add_test(
                    NAME dak-mora-native-smoke
                    COMMAND dak_mora_native --self-test
                )
                set_tests_properties(dak-mora-native-smoke PROPERTIES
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


install(TARGETS dak_compute_fabric ARCHIVE DESTINATION lib)
install(FILES native/compute-fabric/include/dak_compute_fabric.h DESTINATION include/dak)
