cmake_minimum_required(VERSION 3.21)
project(DuckOS VERSION 0.1.0 LANGUAGES C)

include(CheckLanguage)
check_language(CXX)
if(CMAKE_CXX_COMPILER)
    enable_language(CXX)
endif()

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

# Bounded kernel capability ledger: quota reservation, delegation and revocation.
add_library(dak_capability_ledger STATIC
    kernel/core/capability_ledger.c
    kernel/core/capability_ledger.h
)
target_include_directories(dak_syscall_policy PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
set_target_properties(dak_syscall_policy PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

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

# Pure C11 NOO LAN admission policy; native enforcement is owned by the kernel network provider.
add_library(dak_noo_lan_policy STATIC
    foundation/noo_lan_policy.c
    foundation/noo_lan_policy.h
)
target_include_directories(dak_noo_lan_policy PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_noo_lan_policy PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_bav_evidence PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_bav_evidence PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_bav_evidence PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_bav_evidence INTERFACE -fsanitize=address,undefined)
endif()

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

# Keep the established umbrella names as interface-only compatibility aliases.
add_library(dak_interrupt_tables INTERFACE)
target_include_directories(dak_interrupt_tables INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
target_link_libraries(dak_interrupt_tables INTERFACE
    dak_idt
    dak_gdt_descriptor
)

# Compatibility umbrella: existing consumers can keep linking this target,
# while tests and new components link only the owning native module.
add_library(DAK_boot_contract INTERFACE)
target_include_directories(DAK_boot_contract INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
target_link_libraries(DAK_boot_contract INTERFACE
    dak_boot_info
    dak_product_identity
    dak_frame_allocator
    dak_kernel_invariants
    dak_interrupt_tables
    dak_event_journal
    dak_capability_ledger
    dak_syscall_policy
    dak_mora_theme_contract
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
    dak_idt
    dak_gdt_descriptor
    dak_event_journal
    dak_noo_lan_policy
)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /sdl)
        if(target STREQUAL "dak_capability_ledger")
            target_compile_options(${target} PRIVATE /experimental:c11atomics)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endforeach()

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
            dak_idt
            dak_gdt_descriptor
            dak_event_journal
            duckos_desktop_ipc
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

include(CTest)
if(BUILD_TESTING)
    add_executable(DAK_boot_info_tests tests/test_boot_info.c)
    target_link_libraries(DAK_boot_info_tests PRIVATE dak_boot_info)
    if(MSVC)
        target_compile_options(DAK_boot_info_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(DAK_boot_info_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME DAK-boot-info-contract COMMAND DAK_boot_info_tests)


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

# DAK-owned Reaper Affect System: bounded expressive profiles and host-side transforms.
add_library(dak_reaper_affect STATIC
    native/reaper/src/affect.c
    native/reaper/include/dak/reaper/affect.h
)
target_include_directories(dak_reaper_affect PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include)
set_target_properties(dak_reaper_affect PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_reaper_affect PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_reaper_affect PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_reaper_affect PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_reaper_affect INTERFACE -fsanitize=address,undefined)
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
        target_compile_options(dak_capability_ledger_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_capability_ledger_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_capability_ledger_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_capability_ledger_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-kernel-capability-ledger-v1 COMMAND dak_capability_ledger_tests)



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
    src/game_animation.c
    src/game_render.c
    include/dak/game/engine.h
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
    native/processor_control/power_runtime.c
    kernel/processor/x86_64_power_discovery.c
)
target_include_directories(dak_processor_control PUBLIC
    native/processor_control/include
    kernel/processor
)
set_target_properties(dak_processor_control PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_processor_control PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_processor_control PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()


# Freestanding C11 scheduler plus the integrated weighted performance policy.
add_library(dak_kernel_scheduler STATIC
    kernel/processor/scheduler.c
    kernel/processor/perf_policy.c
)
target_include_directories(dak_kernel_scheduler PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/processor
)
set_target_properties(dak_kernel_scheduler PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_kernel_scheduler PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_scheduler PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_kernel_scheduler PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_kernel_scheduler INTERFACE -fsanitize=address,undefined)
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


# Bounded adaptive resource policy shared by the freestanding kernel and host tests.
add_library(dak_resource_governor STATIC
    foundation/resource_governor.c
    foundation/resource_governor.h
)
target_include_directories(dak_resource_governor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
set_target_properties(dak_resource_governor PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_resource_governor PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_resource_governor PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_resource_governor PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_resource_governor INTERFACE -fsanitize=address,undefined)
endif()

include(CTest)

# Moi local AI virtual-fitting request contract (host-side C11 metadata only).
add_library(dak_moi_photo_contract STATIC
    projects/vertical-wardrobe/native/photo_asset_contract.c
    projects/vertical-wardrobe/native/photo_asset_contract.h
)
target_include_directories(dak_moi_photo_contract PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/projects/vertical-wardrobe/native
)
set_target_properties(dak_moi_photo_contract PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_moi_photo_contract PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_moi_photo_contract PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()

# Native DAK Atomic Update & Recovery core (host-testable C11 policy engine).
add_subdirectory(aur)

if(BUILD_TESTING)

    add_executable(dak_driver_core_tests tests/test_driver_core.c)
    target_link_libraries(dak_driver_core_tests PRIVATE dak_driver_core)
    set_target_properties(dak_driver_core_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_driver_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_driver_core_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_driver_core_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_driver_core_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-universal-driver-core COMMAND dak_driver_core_tests)

    add_executable(dak_pci_core_tests tests/test_pci_core.c)
    target_link_libraries(dak_pci_core_tests PRIVATE dak_pci_core)
    set_target_properties(dak_pci_core_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_pci_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_pci_core_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_pci_core_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_pci_core_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-pci-native-enumeration COMMAND dak_pci_core_tests)

    add_executable(dak_hw_resources_tests tests/test_hw_resources.c)
    target_link_libraries(dak_hw_resources_tests PRIVATE dak_hw_resources_core)
    set_target_properties(dak_hw_resources_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_hw_resources_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_hw_resources_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-hardware-resource-ownership COMMAND dak_hw_resources_tests)

    add_executable(dak_device_classes_tests tests/test_device_classes.c)
    target_link_libraries(dak_device_classes_tests PRIVATE dak_device_classes_core)
    set_target_properties(dak_device_classes_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_device_classes_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_device_classes_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-device-classes-usb-xhci COMMAND dak_device_classes_tests)

    add_executable(dak_acpi_madt_tests tests/test_acpi_madt.c)
    target_link_libraries(dak_acpi_madt_tests PRIVATE dak_acpi_madt_core)
    set_target_properties(dak_acpi_madt_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_acpi_madt_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_acpi_madt_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-acpi-madt-inventory COMMAND dak_acpi_madt_tests)

    add_executable(dak_platform_arch_tests tests/test_platform_arch.c)
    target_link_libraries(dak_platform_arch_tests PRIVATE dak_platform_arch_core)
    set_target_properties(dak_platform_arch_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_platform_arch_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_platform_arch_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-platform-architecture-profiles COMMAND dak_platform_arch_tests)

    add_executable(dak_driver_package_tests tests/test_driver_package.c)
    target_link_libraries(dak_driver_package_tests PRIVATE dak_driver_package_core)
    set_target_properties(dak_driver_package_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_driver_package_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_driver_package_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-driver-package-install-rollback COMMAND dak_driver_package_tests)

    add_executable(dak_firmware_inventory_tests tests/test_firmware_inventory.c)
    target_link_libraries(dak_firmware_inventory_tests PRIVATE dak_firmware_inventory_core)
    set_target_properties(dak_firmware_inventory_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_firmware_inventory_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_firmware_inventory_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-firmware-inventory COMMAND dak_firmware_inventory_tests)

    add_executable(dak_acpi_mcfg_tests tests/test_acpi_mcfg.c)
    target_link_libraries(dak_acpi_mcfg_tests PRIVATE dak_acpi_mcfg_core)
    set_target_properties(dak_acpi_mcfg_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_acpi_mcfg_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_acpi_mcfg_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-acpi-mcfg-parser COMMAND dak_acpi_mcfg_tests)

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

    add_executable(dak_game_engine_tests tests/test_game_engine.c)
    target_link_libraries(dak_game_engine_tests PRIVATE dak_game_engine)
    set_target_properties(dak_game_engine_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(DAK_frame_allocator_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(DAK_frame_allocator_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME DAK-frame-allocator COMMAND DAK_frame_allocator_tests)

    add_executable(dak_game_visual_contract_tests tests/test_game_visual_contract.c)
    target_link_libraries(dak_game_visual_contract_tests PRIVATE dak_game_visual_contract)
    set_target_properties(dak_game_visual_contract_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_game_visual_contract_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_game_visual_contract_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_visual_contract_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_game_visual_contract_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-game-visual-contract COMMAND dak_game_visual_contract_tests)

    add_executable(dak_sprite_renderer_tests tests/test_sprite_renderer.c)
    target_link_libraries(dak_sprite_renderer_tests PRIVATE dak_sprite_renderer)
    set_target_properties(dak_sprite_renderer_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_sprite_renderer_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_sprite_renderer_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_sprite_renderer_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_sprite_renderer_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-sprite-renderer COMMAND dak_sprite_renderer_tests)

    add_executable(dak_game_animation_tests tests/test_game_animation.c)
    target_link_libraries(dak_game_animation_tests PRIVATE dak_game_engine)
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
    add_test(NAME dak-game-animation-stream COMMAND dak_game_animation_tests)

    add_executable(dak_game_render_tests tests/test_game_render.c)
    target_link_libraries(dak_game_render_tests PRIVATE dak_game_engine)
    set_target_properties(dak_game_render_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_game_render_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_game_render_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_game_render_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_game_render_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-game-live-sprite-rendering COMMAND dak_game_render_tests)

    if(CMAKE_CXX_COMPILER)
        add_executable(potreby_animation_render_bridge_tests
            projects/potreby/integration/potreby_dak_animation_bridge.cpp
            projects/potreby/integration/tests/test_dak_animation_bridge.cpp
        )
        target_include_directories(potreby_animation_render_bridge_tests PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/projects/potreby/integration
        )
        target_link_libraries(potreby_animation_render_bridge_tests PRIVATE dak_game_engine)
        set_target_properties(potreby_animation_render_bridge_tests PROPERTIES
            CXX_STANDARD 20
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options(potreby_animation_render_bridge_tests PRIVATE /W4 /sdl)
        else()
            target_compile_options(potreby_animation_render_bridge_tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow
            )
        endif()
        if(DAK_ENABLE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(potreby_animation_render_bridge_tests PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(potreby_animation_render_bridge_tests PRIVATE
                -fsanitize=address,undefined
            )
        endif()
        add_test(NAME potreby-animation-render-bridge COMMAND potreby_animation_render_bridge_tests)
    endif()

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

    add_executable(dak_processor_power_runtime_tests
        native/processor_control/tests/test_power_runtime.c
    )
    target_link_libraries(dak_processor_power_runtime_tests PRIVATE dak_processor_control)
    set_target_properties(dak_processor_power_runtime_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_processor_power_runtime_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_processor_power_runtime_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-processor-power-runtime COMMAND dak_processor_power_runtime_tests)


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

    add_executable(dak_reaper_affect_tests native/reaper/tests/test_affect.c)
    target_link_libraries(dak_reaper_affect_tests PRIVATE dak_reaper_affect)
    set_target_properties(dak_reaper_affect_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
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
        target_compile_options(DAK_idt_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(DAK_idt_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME DAK-idt-contract COMMAND DAK_idt_tests)

    add_executable(DAK_gdt_tests tests/test_gdt.c)
    target_link_libraries(DAK_gdt_tests PRIVATE dak_gdt_descriptor)
    if(MSVC)
        target_compile_options(DAK_gdt_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(DAK_gdt_tests PRIVATE -Wall -Wextra -Wpedantic)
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
    add_custom_target(DAK-boot-iso
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/boot/build-iso.sh"
            --work-dir "${CMAKE_BINARY_DIR}/DAK-boot"
            --output "${CMAKE_BINARY_DIR}/DAK-Stage1-x86_64.iso"
        BYPRODUCTS
            "${CMAKE_BINARY_DIR}/DAK-Stage1-x86_64.iso"
            "${CMAKE_BINARY_DIR}/DAK-Stage1-x86_64.iso.sha256"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
        COMMENT "Building the DAK x86_64 BIOS/UEFI stage-1 ISO"
    )
    # Transitional CMake aliases for older automation.
    add_custom_target(dakos-boot-iso DEPENDS dak-boot-iso)
    add_custom_target(duckos-boot-iso DEPENDS dak-boot-iso)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    add_custom_target(DAK-release-iso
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
    include(CheckLanguage)
    check_language(CXX)
    if(CMAKE_CXX_COMPILER)
        enable_language(CXX)
        set(CMAKE_CXX_STANDARD 17)
        set(CMAKE_CXX_STANDARD_REQUIRED ON)
        set(CMAKE_CXX_EXTENSIONS OFF)

        find_package(Qt6 6.4 COMPONENTS Widgets QUIET)
        if(Qt6_FOUND)
            add_executable(potreby_native
                projects/potreby/host/qt/main.cpp
            )
            target_include_directories(potreby_native PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/projects/potreby/include
            )
            target_link_libraries(potreby_native PRIVATE Qt6::Widgets potreby_combat)
            target_compile_definitions(potreby_native PRIVATE
                POTREBY_DATA_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/projects/potreby/data\"
            )
            set_target_properties(potreby_native PROPERTIES
                CXX_STANDARD 17
                CXX_STANDARD_REQUIRED ON
                CXX_EXTENSIONS OFF
            )
            if(MSVC)
                target_compile_options(potreby_native PRIVATE /W4 /permissive-)
            else()
                target_compile_options(potreby_native PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
            endif()

            if(BUILD_TESTING)
                add_test(NAME potreby-native-assets COMMAND potreby_native --self-test)
                set_tests_properties(potreby-native-assets PROPERTIES
                    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                )
            endif()

            add_executable(dak_mora_native
                mora/native/main.cpp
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
            set(DAK_DUCK_FOUNDRY_FONT_DIR
                "${CMAKE_CURRENT_SOURCE_DIR}/design-system/type-foundry/duck-foundry-150/fonts"
            )
            target_compile_definitions(dak_mora_native PRIVATE
                DAK_MORA_CATALOG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/apps.json\"
                DAK_MORA_THEME_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/theme.json\"
                DAK_POTREBY_EXECUTABLE_PATH=\"$<TARGET_FILE:potreby_native>\"
            )
            add_dependencies(dak_mora_native potreby_native)
            if(MSVC)
                target_compile_definitions(dak_mora_native PRIVATE DAK_RCC_COMPILER_MSVC=1)
            endif()
            if(MSVC)
                target_compile_options(dak_mora_native PRIVATE /W4 /permissive-)
            else()
                target_compile_options(dak_mora_native PRIVATE -Wall -Wextra -Wpedantic)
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
                    NAME dak-mora-native-smoke
                    COMMAND dak_mora_native --self-test
                )
                set_tests_properties(dak-mora-native-smoke PROPERTIES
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
            endif()
        else()
            message(STATUS "Qt 6 Widgets was not found; the optional native Mora target is skipped.")
        endif()
    else()
        message(STATUS "No C++ compiler was found; the optional native Mora target is skipped.")
    endif()
endif()

# C11 access catalogue and registry consistency test.
add_subdirectory(native/function_access)
