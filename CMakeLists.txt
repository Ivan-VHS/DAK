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

add_library(dak_kernel_invariants STATIC
    kernel/core/invariants.c
    kernel/core/invariants.h
    kernel/core/cycle_sentinel.c
    kernel/core/cycle_sentinel.h
)
target_include_directories(dak_kernel_invariants PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)

# Bounded, allocation-free SPSC transport for kernel message channels.
add_library(dak_kernel_ipc_ring STATIC
    kernel/core/ipc_ring.c
    kernel/core/ipc_ring.h
)
target_include_directories(dak_kernel_ipc_ring PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
set_target_properties(dak_kernel_ipc_ring PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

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

# Bounded, host-side repository mesh composition; never linked into the kernel.
add_library(dak_mesh4 STATIC foundation/mesh4.c include/dak/federation/mesh4.h)
target_include_directories(dak_mesh4 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_mesh4 PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
add_executable(dak_mesh4_cli tools/mesh4_cli.c)
target_link_libraries(dak_mesh4_cli PRIVATE dak_mesh4)
set_target_properties(dak_mesh4_cli PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_mesh4_cli PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_mesh4_cli PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Bounded, heap-free kernel authority ledger; also linked into the Stage 1 image.
add_library(dak_capability_ledger STATIC
    kernel/core/capability_ledger.c
    kernel/core/capability_ledger.h
)
target_include_directories(dak_capability_ledger PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
set_target_properties(dak_capability_ledger PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# Reaper application request envelope: pure native validation before DAK policy dispatch.
add_library(dak_reaper_app_request STATIC
    integrations/reaper/app_request.c
    integrations/reaper/app_request.h
)
target_include_directories(dak_reaper_app_request PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/integrations/reaper
)
set_target_properties(dak_reaper_app_request PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_reaper_app_request PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_reaper_app_request PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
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

add_library(dak_boot_contract INTERFACE)
target_include_directories(dak_boot_contract INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
target_link_libraries(dak_boot_contract INTERFACE
    dak_boot_info
    dak_page_table
    dak_frame_allocator
    dak_buddy_allocator
    dak_kernel_invariants
    dak_kernel_ipc_ring
    dak_interrupt_tables
    dak_event_journal
    dak_mora_theme_contract
)

foreach(target
    dak_boot_info
    dak_page_table
    dak_kernel_invariants
    dak_kernel_ipc_ring
    dak_frame_allocator
    dak_buddy_allocator
    dak_idt
    dak_gdt_descriptor
    dak_event_journal
    dak_capability_ledger
    dak_mesh4
)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /sdl)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endforeach()

add_library(dak_desktop_ipc STATIC
    foundation/desktop_ipc.c
    foundation/desktop_ipc.h
    projects/reaper/src/system.c
    projects/reaper/src/dabi64_desktop.c
)
target_include_directories(dak_desktop_ipc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/projects/reaper/include
)
set_target_properties(dak_desktop_ipc PROPERTIES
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
            dak_page_table
            dak_kernel_invariants
            dak_kernel_ipc_ring
            dak_frame_allocator
            dak_buddy_allocator
            dak_idt
            dak_gdt_descriptor
            dak_event_journal
            dak_capability_ledger
            dak_mesh4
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
target_compile_definitions(dak_reaper_system_abi PUBLIC DAK_DABI64_STATIC)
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
    target_compile_options(dak_system_runtime PUBLIC /experimental:c11atomics)
else()
    target_compile_options(dak_system_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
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

    # DAK-owned host-service broker; parser/VM mechanics remain in Reaper.
    if(TARGET reaper_format_fabric)
        add_library(dak_format_services STATIC
            native/formats/format_service.c
            include/dak/formats/format_service.h
        )
        target_include_directories(dak_format_services PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/include
        )
        target_link_libraries(dak_format_services PUBLIC reaper_format_fabric)
        set_target_properties(dak_format_services PROPERTIES
            C_STANDARD 11
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options(dak_format_services PRIVATE /W4 /sdl)
        else()
            target_compile_options(dak_format_services PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow
            )
        endif()
    endif()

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

# DAK-owned Potreby visual metadata validator; it does not render or mutate assets.
add_library(dak_game_visual_contract STATIC
    src/game_visual_contract.c
    include/dak/game/visual_contract.h
)
target_include_directories(dak_game_visual_contract PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_game_visual_contract PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_game_visual_contract PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_game_visual_contract PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_game_visual_contract PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_game_visual_contract INTERFACE -fsanitize=address,undefined)
endif()

# DAK-owned processor control plane migrated from Reaper.
add_library(dak_processor_control STATIC native/processor_control/processor_control.c)
target_include_directories(dak_processor_control PUBLIC native/processor_control/include)
set_target_properties(dak_processor_control PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_processor_control PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_processor_control PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# DAK classic installer safety core (host-side validation; no raw-device I/O).
add_library(dak_installer_safety STATIC
    src/installer_safety.c
    include/dak/installer/safety.h
)
target_include_directories(dak_installer_safety PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_installer_safety PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_installer_safety PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_installer_safety PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_installer_safety PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_installer_safety INTERFACE -fsanitize=address,undefined)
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

# DAK Installer v1: shared policy engine and host-testable frontends.
add_library(dak_installer_core STATIC
    native/installer/installer.c
    native/installer/storage_manager.c
    native/installer/ui.c
)
target_include_directories(dak_installer_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(dak_installer_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_installer_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_installer_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_installer_core PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
endif()

add_executable(dak-installer-tui native/installer/tui_main.c)
target_link_libraries(dak-installer-tui PRIVATE dak_installer_core)
set_target_properties(dak-installer-tui PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_link_options(dak-installer-tui PRIVATE -fsanitize=address,undefined)
endif()

include(CTest)

# Bounded user-space foreign-source intake; never linked into the freestanding kernel.
add_subdirectory(native/polyglot)

# Native DAK Atomic Update & Recovery core (host-testable C11 policy engine).
add_subdirectory(aur)

# User-space IVHS app install policy is separate from system-image A/B updates.
add_subdirectory(native/pkg)

if(BUILD_TESTING)
    add_executable(dak_security_foundation_tests
        native/tests/test_security_foundation.c
        foundation/security.c
    )
    target_include_directories(dak_security_foundation_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    )
    set_target_properties(dak_security_foundation_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_security_foundation_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_security_foundation_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_security_foundation_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_security_foundation_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-security-foundation COMMAND dak_security_foundation_tests)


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

    add_executable(dak_mesh4_tests tests/test_mesh4.c)
    target_link_libraries(dak_mesh4_tests PRIVATE dak_mesh4)
    set_target_properties(dak_mesh4_tests PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(dak_mesh4_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mesh4_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-repository-mesh-a4 COMMAND dak_mesh4_tests)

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

    add_executable(dak_processor_control_tests native/processor_control/tests/test_processor_control.c)
    target_link_libraries(dak_processor_control_tests PRIVATE dak_processor_control)
    add_test(NAME dak-processor-control-contracts COMMAND dak_processor_control_tests)

    add_executable(dak_kernel_power_tests tests/test_power_manager.c)
    target_link_libraries(dak_kernel_power_tests PRIVATE dak_kernel_power)
    set_target_properties(dak_kernel_power_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_kernel_power_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_power_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_kernel_power_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_kernel_power_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-kernel-power-manager COMMAND dak_kernel_power_tests)

    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" AND
       CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
        add_executable(dak_kernel_power_idle_tests tests/test_power_idle.c)
        target_link_libraries(dak_kernel_power_idle_tests PRIVATE dak_kernel_power)
        set_target_properties(dak_kernel_power_idle_tests PROPERTIES
            C_STANDARD 11
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options(dak_kernel_power_idle_tests PRIVATE /W4 /sdl)
        else()
            target_compile_options(dak_kernel_power_idle_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endif()
        if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(dak_kernel_power_idle_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(dak_kernel_power_idle_tests PRIVATE -fsanitize=address,undefined)
        endif()
        add_test(NAME dak-kernel-power-idle-admission COMMAND dak_kernel_power_idle_tests)

    endif()

        add_executable(dak_kernel_resources_tests tests/test_resource_manager.c)
        target_link_libraries(dak_kernel_resources_tests PRIVATE dak_kernel_resources)
        set_target_properties(dak_kernel_resources_tests PROPERTIES
            C_STANDARD 11
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options(dak_kernel_resources_tests PRIVATE /W4 /sdl)
        else()
            target_compile_options(dak_kernel_resources_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endif()
        if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(dak_kernel_resources_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(dak_kernel_resources_tests PRIVATE -fsanitize=address,undefined)
        endif()
        add_test(NAME dak-kernel-resource-manager COMMAND dak_kernel_resources_tests)

        add_executable(dak_kernel_firmware_tests tests/test_firmware_inventory.c)
        target_link_libraries(dak_kernel_firmware_tests PRIVATE dak_kernel_firmware)
        set_target_properties(dak_kernel_firmware_tests PROPERTIES
            C_STANDARD 11
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options(dak_kernel_firmware_tests PRIVATE /W4 /sdl)
        else()
            target_compile_options(dak_kernel_firmware_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endif()
        if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(dak_kernel_firmware_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(dak_kernel_firmware_tests PRIVATE -fsanitize=address,undefined)
        endif()

    add_test(NAME dak-kernel-firmware-inventory COMMAND dak_kernel_firmware_tests)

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
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_page_table_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_page_table_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-page-table COMMAND dak_page_table_tests)

    add_executable(dak_event_journal_tests tests/test_event_journal.c)
    target_link_libraries(dak_event_journal_tests PRIVATE dak_event_journal)
    if(MSVC)
        target_compile_options(dak_boot_info_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_boot_info_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-boot-info-contract COMMAND dak_boot_info_tests)

    add_executable(dak_frame_allocator_tests tests/test_frame_allocator.c)
    target_link_libraries(dak_frame_allocator_tests PRIVATE dak_frame_allocator)
    if(MSVC)
        target_compile_options(dak_frame_allocator_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_frame_allocator_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-frame-allocator COMMAND dak_frame_allocator_tests)

    add_executable(dak_cycle_sentinel_tests tests/test_cycle_sentinel.c)
    target_link_libraries(dak_cycle_sentinel_tests PRIVATE dak_kernel_invariants)
    set_target_properties(dak_cycle_sentinel_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_cycle_sentinel_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_cycle_sentinel_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-cycle-sentinel-contracts COMMAND dak_cycle_sentinel_tests)

    add_executable(dakos_boot_info_tests tests/test_boot_info.c)
    target_link_libraries(dakos_boot_info_tests PRIVATE dak_boot_info)
    if(MSVC)
        target_compile_options(dakos_page_table_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dakos_page_table_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dakos_page_table_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dakos_page_table_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dakos-page-table-contract COMMAND dakos_page_table_tests)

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

    add_executable(dak_image_layout_contract_tests tests/test_layout.c)
    target_link_libraries(dak_image_layout_contract_tests PRIVATE dak_image_layout_contract)
    set_target_properties(dak_image_layout_contract_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_image_layout_contract_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_image_layout_contract_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-image-layout-native-contracts COMMAND dak_image_layout_contract_tests)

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
endif()

option(DAK_BUILD_NATIVE_MORA "Build the host-native Mora desktop shell when Qt 6 Widgets is available" ON)
if(DAK_BUILD_NATIVE_MORA)
    if(DAK_APPROVAL_HAS_CXX)

        find_package(Qt6 6.4 COMPONENTS Widgets QUIET)
        if(Qt6_FOUND)
            add_executable(dak_mora_native
                mora/native/main.cpp
                mora/native/settings_center.cpp
                mora/native/settings_center.h
            )
            target_link_libraries(dak_mora_native PRIVATE Qt6::Widgets dak_settings_contract)
            target_compile_definitions(dak_mora_native PRIVATE
                DAK_MORA_CATALOG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/apps.json\"
                DAK_MORA_THEME_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/theme.json\"
            )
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
