cmake_minimum_required(VERSION 3.21)
project(DAK VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DAK_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(DUCKOS_ENABLE_SANITIZERS "Deprecated compatibility alias for DAK_ENABLE_SANITIZERS" OFF)
if(DUCKOS_ENABLE_SANITIZERS)
    message(DEPRECATION "Use DAK_ENABLE_SANITIZERS instead of DUCKOS_ENABLE_SANITIZERS.")
    set(DAK_ENABLE_SANITIZERS ON)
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
target_link_libraries(duckos_boot_contract
    PUBLIC duckos_kernel_invariants duckos_x86_64_descriptor_contract
)

foreach(target duckos_boot_contract duckos_kernel_invariants duckos_x86_64_descriptor_contract)
    if(MSVC)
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
    else()
        message(FATAL_ERROR "DUCKOS_ENABLE_SANITIZERS requires GCC or Clang")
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
    add_test(NAME duckos-boot-info-contract COMMAND duckos_boot_info_tests)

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
    add_test(NAME duckos-frame-allocator COMMAND duckos_frame_allocator_tests)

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
    add_test(NAME duckos-idt-contract COMMAND duckos_idt_tests)

    add_executable(duckos_page_table_tests tests/test_page_table.c)
    target_link_libraries(duckos_page_table_tests PRIVATE duckos_boot_contract)
    if(MSVC)
        target_compile_options(duckos_page_table_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_page_table_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME duckos-x86-64-gdt-tss COMMAND duckos_gdt_tests)

    if(DAK_BUILD_KERNEL_INTEGRITY_CORE)
        foreach(test_name IN ITEMS rule_epoch predictive_guard app_sector)
            add_executable(dak_test_${test_name} tests/test_${test_name}.c)
            target_link_libraries(dak_test_${test_name} PRIVATE dak_kernel_core)
            if(MSVC)
                target_compile_options(dak_test_${test_name} PRIVATE /W4 /sdl)
            else()
                target_compile_options(dak_test_${test_name} PRIVATE -Wall -Wextra -Wpedantic -Werror)
            endif()
            add_test(NAME dak-${test_name} COMMAND dak_test_${test_name})
        endforeach()
    endif()
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    enable_language(ASM)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "The freestanding x86_64 kernel target requires GCC or Clang.")
    endif()

    add_executable(dak_kernel_stage1
        kernel/boot/entry.c foundation/boot_info.c foundation/frame_allocator.c
        kernel/core/invariants.c foundation/idt.c foundation/gdt_descriptor.c
        kernel/arch/x86_64/gdt.c kernel/arch/x86_64/interrupts.c
        kernel/arch/x86_64/segments.S kernel/arch/x86_64/exceptions.S
    )
    set_target_properties(dak_kernel_stage1 PROPERTIES
        OUTPUT_NAME "dak-kernel-stage1" SUFFIX ".elf"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/kernel"
        POSITION_INDEPENDENT_CODE OFF
    )
    set_property(TARGET dak_kernel_stage1 APPEND PROPERTY LINK_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/kernel/linker.ld"
    )
    target_include_directories(dak_kernel_stage1 PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/foundation"
        "${CMAKE_CURRENT_SOURCE_DIR}/kernel/core"
        "${CMAKE_CURRENT_SOURCE_DIR}/kernel/arch/x86_64"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/limine-protocol"
    )
    target_compile_options(dak_kernel_stage1 PRIVATE
        $<$<COMPILE_LANGUAGE:C>:-std=c11>
        $<$<COMPILE_LANGUAGE:C>:-O2>
        $<$<COMPILE_LANGUAGE:C>:-Wall>
        $<$<COMPILE_LANGUAGE:C>:-Wextra>
        $<$<COMPILE_LANGUAGE:C>:-Werror>
        $<$<COMPILE_LANGUAGE:C>:-ffreestanding>
        $<$<COMPILE_LANGUAGE:C>:-fno-stack-protector>
        $<$<COMPILE_LANGUAGE:C>:-fno-pic>
        $<$<COMPILE_LANGUAGE:C>:-fno-pie>
        $<$<COMPILE_LANGUAGE:C>:-fno-builtin>
        $<$<COMPILE_LANGUAGE:C>:-fno-asynchronous-unwind-tables>
        $<$<COMPILE_LANGUAGE:C>:-fno-unwind-tables>
        $<$<COMPILE_LANGUAGE:C>:-fno-omit-frame-pointer>
        $<$<COMPILE_LANGUAGE:C>:-m64>
        $<$<COMPILE_LANGUAGE:C>:-mcmodel=kernel>
        $<$<COMPILE_LANGUAGE:C>:-mno-red-zone>
        $<$<COMPILE_LANGUAGE:C>:-mgeneral-regs-only>
        $<$<COMPILE_LANGUAGE:ASM>:-m64>
        $<$<COMPILE_LANGUAGE:ASM>:-mcmodel=kernel>
        $<$<COMPILE_LANGUAGE:ASM>:-mno-red-zone>
        $<$<COMPILE_LANGUAGE:ASM>:-fno-pic>
        $<$<COMPILE_LANGUAGE:ASM>:-fno-pie>
    )
    target_link_options(dak_kernel_stage1 PRIVATE
        -m64 -mcmodel=kernel -mno-red-zone -fno-pic -fno-pie
        -nostdlib -static -no-pie
        "-Wl,-z,max-page-size=0x1000"
        "-Wl,-T,${CMAKE_CURRENT_SOURCE_DIR}/kernel/linker.ld"
        "-Wl,--build-id=none"
    )
    add_custom_target(dak-boot-iso
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/boot/build-iso.sh"
            --kernel "$<TARGET_FILE:dak_kernel_stage1>"
            --work-dir "${CMAKE_BINARY_DIR}/dak-boot"
            --output "${CMAKE_BINARY_DIR}/DuckOS-Stage1-x86_64.iso"
        DEPENDS dak_kernel_stage1
        BYPRODUCTS
            "${CMAKE_BINARY_DIR}/DuckOS-Stage1-x86_64.iso"
            "${CMAKE_BINARY_DIR}/DuckOS-Stage1-x86_64.iso.sha256"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
        COMMENT "Building the DAK x86_64 BIOS/UEFI stage-1 ISO"
    )
    add_custom_target(duckos-boot-iso DEPENDS dak-boot-iso)
endif()


if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    add_custom_target(duckos-release-iso
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/boot/build-release-iso.sh"
            --work-dir "${CMAKE_BINARY_DIR}/release"
            --output "${CMAKE_BINARY_DIR}/DuckOS-Release-x86_64.iso"
        BYPRODUCTS
            "${CMAKE_BINARY_DIR}/DuckOS-Release-x86_64.iso"
            "${CMAKE_BINARY_DIR}/DuckOS-Release-x86_64.iso.sha256"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
        COMMENT "Building the DuckOS ecosystem release ISO and testing federated projects"
    )
endif()

option(DAK_BUILD_NATIVE_DESKTOP "Build the DAK host-native desktop shell when Qt 6 Widgets is available" ON)
if(DAK_BUILD_NATIVE_DESKTOP)
    include(CheckLanguage)
    check_language(CXX)
    if(CMAKE_CXX_COMPILER)
        enable_language(CXX)
        set(CMAKE_CXX_STANDARD 17)
        set(CMAKE_CXX_STANDARD_REQUIRED ON)
        set(CMAKE_CXX_EXTENSIONS OFF)

        find_package(Qt6 COMPONENTS Widgets QUIET)
        if(Qt6_FOUND AND TARGET Qt6::Widgets)
            message(STATUS "DAK: Qt6 Widgets found (version ${Qt6_VERSION}), enabling dak_desktop_native.")
            add_executable(dak_desktop_native
                mora/native/main.cpp
            )
            target_link_libraries(dak_desktop_native PRIVATE Qt6::Widgets)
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
    else()
        message(STATUS "No C++ compiler was found; the optional native Mora target is skipped.")
    endif()
endif()
