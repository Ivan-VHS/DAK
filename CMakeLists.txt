cmake_minimum_required(VERSION 3.21)
project(DuckOS VERSION 0.1.0 LANGUAGES C)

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
    dak_fault_guard
    dak_capability_ledger
    dak_mora_theme_contract
)

foreach(target
    dak_boot_info
    dak_product_identity
    dak_device_target_profile
    dak_kernel_invariants
    dak_frame_allocator
    dak_idt
    dak_gdt_descriptor
    dak_event_journal
    dak_fault_guard
    dak_capability_ledger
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
    native/reaper/src/system.c
    native/reaper/src/dabi64_desktop.c
)
target_include_directories(duckos_desktop_ipc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/native/reaper/include)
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
            dak_product_identity
            dak_device_target_profile
            dak_kernel_invariants
            dak_frame_allocator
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

    add_executable(DAK_frame_allocator_tests tests/test_frame_allocator.c)
    target_link_libraries(DAK_frame_allocator_tests PRIVATE dak_frame_allocator)
    target_include_directories(DAK_frame_allocator_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
    )
    if(MSVC)
        target_compile_options(DAK_frame_allocator_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(DAK_frame_allocator_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME DAK-frame-allocator COMMAND DAK_frame_allocator_tests)

    add_executable(DAK_idt_tests tests/test_idt.c)
    target_link_libraries(DAK_idt_tests PRIVATE dak_idt)
    target_include_directories(DAK_idt_tests PRIVATE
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
    add_test(NAME DAK-x86-64-gdt-tss COMMAND DAK_gdt_tests)

    add_executable(DAK_kernel_invariant_tests tests/test_kernel_invariants.c)
    target_link_libraries(DAK_kernel_invariant_tests PRIVATE dak_kernel_invariants)
    target_include_directories(DAK_kernel_invariant_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
    )
    if(MSVC)
        target_compile_options(DAK_kernel_invariant_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(DAK_kernel_invariant_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME DAK-kernel-invariants COMMAND DAK_kernel_invariant_tests)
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
endif()
