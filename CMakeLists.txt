cmake_minimum_required(VERSION 3.21)
project(DAK VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DUCKOS_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(DUCKOS_ENABLE_REAPER_CONTRACT_TESTS "Enable Reaper/DuckOS boot-contract parity tests when the submodule is available" ON)
set(DUCKOS_REAPER_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/projects/reaper" CACHE PATH "Path to the Reaper source checkout")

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

add_library(duckos_desktop_ipc STATIC
    foundation/desktop_ipc.c
    foundation/desktop_ipc.h
    projects/reaper/src/system.c
    projects/reaper/src/dabi64_desktop.c
)
target_include_directories(duckos_desktop_ipc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/projects/reaper/include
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

if(MSVC)
    target_compile_options(duckos_boot_contract PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_boot_contract PRIVATE -Wall -Wextra -Wpedantic)
endif()



add_library(duckos_framebuffer_compositor STATIC
    kernel/graphics/framebuffer_compositor.c
    kernel/graphics/framebuffer_compositor.h
)
target_include_directories(duckos_framebuffer_compositor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/kernel/graphics
)
if(MSVC)
    target_compile_options(duckos_framebuffer_compositor PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_framebuffer_compositor PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(duckos_capability_broker STATIC
    foundation/capability_broker.c
    foundation/capability_broker.h
)
target_include_directories(duckos_capability_broker PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/foundation
)
target_link_libraries(duckos_capability_broker PUBLIC duckos_desktop_ipc)
if(MSVC)
    target_compile_options(duckos_capability_broker PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_capability_broker PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(DUCKOS_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(duckos_boot_contract PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(duckos_boot_contract PUBLIC -fsanitize=address,undefined)
        target_compile_options(duckos_desktop_ipc PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(duckos_desktop_ipc PUBLIC -fsanitize=address,undefined)
        target_compile_options(duckos_capability_broker PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(duckos_capability_broker PUBLIC -fsanitize=address,undefined)
        target_compile_options(duckos_framebuffer_compositor PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(duckos_framebuffer_compositor PUBLIC -fsanitize=address,undefined)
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
    add_test(NAME duckos-boot-info-contract COMMAND duckos_boot_info_tests)

    add_executable(duckos_boot_info_conformance tests/test_boot_info_conformance.c)
    target_link_libraries(duckos_boot_info_conformance PRIVATE duckos_boot_contract)
    if(MSVC)
        target_compile_options(duckos_boot_info_conformance PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_boot_info_conformance PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if(DUCKOS_ENABLE_REAPER_CONTRACT_TESTS)
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(
            Python3_Interpreter_FOUND
            AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang"
            AND EXISTS "${DUCKOS_REAPER_SOURCE_DIR}/reaper/__main__.py"
        )
            add_test(
                NAME duckos-reaper-boot-contract-parity
                COMMAND ${Python3_EXECUTABLE}
                    "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_reaper_boot_contract.py"
                    --reaper-root "${DUCKOS_REAPER_SOURCE_DIR}"
                    --c-harness "$<TARGET_FILE:duckos_boot_info_conformance>"
            )
            set_tests_properties(duckos-reaper-boot-contract-parity PROPERTIES TIMEOUT 240)
        else()
            message(STATUS "Reaper boot-contract parity disabled: requires Python 3, a GCC/Clang-compatible C toolchain and an initialized Reaper checkout")
        endif()
    endif()
    add_test(NAME duckos-idt-contract COMMAND duckos_idt_tests)

    add_executable(duckos_desktop_ipc_tests tests/test_desktop_ipc.c)
    target_link_libraries(duckos_desktop_ipc_tests PRIVATE duckos_desktop_ipc)
    if(MSVC)
        target_compile_options(duckos_desktop_ipc_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_desktop_ipc_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME duckos-dabi64-ipc-foundation COMMAND duckos_desktop_ipc_tests)

    add_executable(duckos_capability_broker_tests tests/test_capability_broker.c)
    target_link_libraries(duckos_capability_broker_tests PRIVATE duckos_capability_broker)
    if(MSVC)
        target_compile_options(duckos_capability_broker_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_capability_broker_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME duckos-capability-broker COMMAND duckos_capability_broker_tests)

    add_executable(duckos_framebuffer_compositor_tests tests/test_framebuffer_compositor.c)
    target_link_libraries(duckos_framebuffer_compositor_tests PRIVATE duckos_framebuffer_compositor)
    if(MSVC)
        target_compile_options(duckos_framebuffer_compositor_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_framebuffer_compositor_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME duckos-framebuffer-compositor COMMAND duckos_framebuffer_compositor_tests)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    add_custom_target(duckos-boot-iso
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/boot/build-iso.sh"
            --work-dir "${CMAKE_BINARY_DIR}/duckos-boot"
            --output "${CMAKE_BINARY_DIR}/DuckOS-Stage1-x86_64.iso"
        BYPRODUCTS
            "${CMAKE_BINARY_DIR}/DuckOS-Stage1-x86_64.iso"
            "${CMAKE_BINARY_DIR}/DuckOS-Stage1-x86_64.iso.sha256"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
        COMMENT "Building the DuckOS x86_64 BIOS/UEFI stage-1 ISO"
    )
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
