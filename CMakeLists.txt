cmake_minimum_required(VERSION 3.21)
project(DAK VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DAK_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(DEFINED DUCKOS_ENABLE_SANITIZERS)
    message(DEPRECATION "DUCKOS_ENABLE_SANITIZERS is deprecated; use DAK_ENABLE_SANITIZERS.")
    if(DUCKOS_ENABLE_SANITIZERS)
        set(DAK_ENABLE_SANITIZERS ON)
    endif()
endif()

add_library(duckos_kernel_invariants STATIC
    kernel/core/invariants.c
    kernel/core/invariants.h
)
target_include_directories(duckos_kernel_invariants
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)

add_library(duckos_x86_64_descriptor_contract STATIC
    foundation/idt.c
    foundation/idt.h
    foundation/page_table.c
    foundation/page_table.h
)
target_include_directories(duckos_x86_64_descriptor_contract
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)

add_library(duckos_boot_contract STATIC
    foundation/boot_info.c
    foundation/boot_info.h
    foundation/frame_allocator.c
    foundation/frame_allocator.h
)
target_include_directories(duckos_boot_contract
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
target_link_libraries(dak_frame_allocator PUBLIC dak_boot_info dak_kernel_invariants)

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
target_include_directories(dak_event_journal PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/foundation)

# Preserve the established aggregate target for downstream bootstrap consumers.
add_library(dak_interrupt_tables INTERFACE)
target_include_directories(dak_interrupt_tables INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/foundation)
target_link_libraries(dak_interrupt_tables INTERFACE dak_idt dak_gdt_descriptor)

# Compatibility umbrella: existing consumers can keep linking this target,
# while tests and new components link only the owning native module.
add_library(dak_boot_contract INTERFACE)
add_library(duckos_boot_contract ALIAS dak_boot_contract)
target_include_directories(dak_boot_contract INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
)
target_link_libraries(dak_boot_contract INTERFACE
    dak_boot_info
    dak_frame_allocator
    dak_kernel_invariants
    dak_interrupt_tables
    dak_event_journal
)

set(_dak_native_targets
    dak_boot_info
    dak_kernel_invariants
    dak_frame_allocator
    dak_idt
    dak_gdt_descriptor
    dak_event_journal
)
if(MSVC)
    foreach(target IN LISTS _dak_native_targets)
        target_compile_options(${target} PRIVATE /W4 /sdl)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

if(DAK_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        foreach(target duckos_boot_contract duckos_kernel_invariants duckos_x86_64_descriptor_contract)
            target_compile_options(${target} PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PUBLIC -fsanitize=address,undefined)
        endforeach()
        target_compile_options(dak_boot_contract INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_boot_contract INTERFACE -fsanitize=address,undefined)
    else()
        message(FATAL_ERROR "DAK_ENABLE_SANITIZERS requires GCC or Clang")
    endif()
endif()


include(CTest)
if(BUILD_TESTING)
    add_executable(duckos_boot_info_tests tests/test_boot_info.c)
    target_link_libraries(duckos_boot_info_tests PRIVATE duckos_boot_contract)
    if(MSVC)
        target_compile_options(duckos_boot_info_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_boot_info_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-boot-info-contract COMMAND duckos_boot_info_tests)

    add_executable(duckos_frame_allocator_tests tests/test_frame_allocator.c)
    target_link_libraries(duckos_frame_allocator_tests PRIVATE duckos_boot_contract)
    target_include_directories(duckos_frame_allocator_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
    )
    if(MSVC)
        target_compile_options(duckos_frame_allocator_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_frame_allocator_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-frame-allocator COMMAND duckos_frame_allocator_tests)

    add_executable(duckos_page_table_tests tests/test_page_table.c)
    target_link_libraries(duckos_page_table_tests PRIVATE duckos_boot_contract)
    if(MSVC)
        target_compile_options(duckos_page_table_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_page_table_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME duckos-x86-page-tables COMMAND duckos_page_table_tests)

    add_executable(duckos_idt_tests tests/test_idt.c)
    target_link_libraries(duckos_idt_tests PRIVATE duckos_boot_contract)
    target_include_directories(duckos_idt_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/arch/x86_64
    )
    if(MSVC)
        target_compile_options(duckos_idt_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_idt_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-idt-contract COMMAND duckos_idt_tests)

    add_executable(duckos_page_table_tests tests/test_page_table.c)
    target_link_libraries(duckos_page_table_tests PRIVATE duckos_boot_contract)
    if(MSVC)
        target_compile_options(duckos_page_table_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_page_table_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-x86-64-gdt-tss COMMAND duckos_gdt_tests)

    add_executable(duckos_event_journal_tests tests/test_event_journal.c)
    target_link_libraries(duckos_event_journal_tests PRIVATE dak_event_journal)
    if(MSVC)
        target_compile_options(duckos_event_journal_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_event_journal_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME duckos-event-journal COMMAND duckos_event_journal_tests)

    add_executable(duckos_kernel_invariant_tests tests/test_kernel_invariants.c)
    target_link_libraries(duckos_kernel_invariant_tests PRIVATE dak_kernel_invariants)
    target_include_directories(duckos_kernel_invariant_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel/core
    )
    if(MSVC)
        target_compile_options(duckos_kernel_invariant_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_kernel_invariant_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dak-kernel-invariants COMMAND duckos_kernel_invariant_tests)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    add_custom_target(dak-boot-iso
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/boot/build-iso.sh"
            --work-dir "${CMAKE_BINARY_DIR}/dak-boot"
            --output "${CMAKE_BINARY_DIR}/DAK-Stage1-x86_64.iso"
        BYPRODUCTS
            "${CMAKE_BINARY_DIR}/DAK-Stage1-x86_64.iso"
            "${CMAKE_BINARY_DIR}/DAK-Stage1-x86_64.iso.sha256"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
        COMMENT "Building the DAK x86_64 BIOS/UEFI stage-1 ISO"
    )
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
    add_custom_target(duckos-release-iso DEPENDS dak-release-iso)
endif()

option(DAK_BUILD_NATIVE_DESKTOP "Build the DAK host-native desktop shell when Qt 6 Widgets is available" ON)
include(CheckLanguage)
check_language(CXX)
if(CMAKE_CXX_COMPILER)
    enable_language(CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    add_library(dak_shell_backend STATIC
        mora/native/shell_backend.cpp
        mora/native/shell_backend.hpp
    )
    target_include_directories(dak_shell_backend PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/mora/native)
    if(WIN32)
        target_link_libraries(dak_shell_backend PUBLIC Psapi)
    endif()
    if(MSVC)
        target_compile_options(dak_shell_backend PRIVATE /W4 /sdl /permissive-)
    else()
        target_compile_options(dak_shell_backend PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if(BUILD_TESTING)
        add_executable(dak_shell_backend_tests tests/test_shell_backend.cpp)
        target_link_libraries(dak_shell_backend_tests PRIVATE dak_shell_backend)
        if(MSVC)
            target_compile_options(dak_shell_backend_tests PRIVATE /W4 /sdl /permissive-)
        else()
            target_compile_options(dak_shell_backend_tests PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        add_test(NAME dak-shell-backend-contract COMMAND dak_shell_backend_tests)
    endif()

    if(DAK_BUILD_NATIVE_DESKTOP)
        find_package(Qt6 6.4 COMPONENTS Widgets QUIET)
        if(Qt6_FOUND)
            add_executable(dak_desktop_native
                mora/native/main.cpp
                mora/native/shell_panels.cpp
                mora/native/shell_panels.hpp
            )
            target_link_libraries(dak_desktop_native PRIVATE Qt6::Widgets dak_shell_backend)
            target_compile_definitions(dak_desktop_native PRIVATE
                DAK_DESKTOP_CATALOG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/apps.json\"
                DAK_DESKTOP_THEME_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/mora/theme.json\"
            )
            if(MSVC)
                target_compile_options(dak_desktop_native PRIVATE /W4 /permissive-)
            else()
                target_compile_options(dak_desktop_native PRIVATE -Wall -Wextra -Wpedantic)
            endif()

            if(BUILD_TESTING AND TARGET dak_desktop_native)
                add_test(
                    NAME dak-native-desktop-smoke
                    COMMAND dak_desktop_native --self-test
                )
                set_tests_properties(dak-native-desktop-smoke PROPERTIES
                    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                )
            endif()
        else()
            message(STATUS "DAK: Qt6 Widgets not found; skipping dak_desktop_native target.")
        endif()
    endif()
else()
    message(STATUS "No C++ compiler was found; the optional DAK shell backend and Qt desktop targets are skipped.")
endif()
