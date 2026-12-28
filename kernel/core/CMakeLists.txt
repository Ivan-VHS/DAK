cmake_minimum_required(VERSION 3.21)
project(DAKKernelCapabilityLedger VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DAK_CAPABILITY_ENABLE_SANITIZERS
    "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_library(dak_kernel_capability_ledger STATIC
    capability_ledger.c
    capability_ledger.h
    effect_policy.c
    effect_policy.h
)
target_include_directories(dak_kernel_capability_ledger
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

add_library(dak_kernel_page_ownership STATIC page_ownership.c page_ownership.h)
target_include_directories(dak_kernel_page_ownership PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(dak_kernel_page_ownership PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)

add_library(dak_kernel_ipc_ring STATIC ipc_ring.c ipc_ring.h)
target_include_directories(dak_kernel_ipc_ring PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(dak_kernel_ipc_ring PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
set_target_properties(dak_kernel_capability_ledger PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(dak_kernel_capability_ledger PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_capability_ledger PRIVATE
        -Wall -Wextra -Wpedantic -Werror
    )
endif()

if(MSVC)
    target_compile_options(dak_kernel_ipc_ring PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_ipc_ring PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

include(CTest)
if(BUILD_TESTING)

    add_executable(dak_kernel_vfs_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../src/vfs.c
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_kernel_vfs.c
    )
    target_include_directories(dak_kernel_vfs_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
    )
    if(MSVC)
        target_compile_options(dak_kernel_vfs_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_vfs_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME dak-kernel-vfs COMMAND dak_kernel_vfs_tests)

    add_executable(dak_kernel_page_ownership_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_page_ownership.c
    )
    target_link_libraries(dak_kernel_page_ownership_tests PRIVATE dak_kernel_page_ownership)
    if(MSVC)
        target_compile_options(dak_kernel_page_ownership_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_page_ownership_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME dak-kernel-page-ownership COMMAND dak_kernel_page_ownership_tests)

    add_executable(dak_kernel_ipc_ring_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_kernel_ipc_ring.c
    )
    target_link_libraries(dak_kernel_ipc_ring_tests PRIVATE dak_kernel_ipc_ring)
    if(MSVC)
        target_compile_options(dak_kernel_ipc_ring_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_ipc_ring_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME dak-kernel-ipc-ring COMMAND dak_kernel_ipc_ring_tests)
    add_executable(dak_kernel_capability_ledger_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_capability_ledger.c
    )
    target_link_libraries(dak_kernel_capability_ledger_tests
        PRIVATE dak_kernel_capability_ledger
    )
    if(MSVC)
        target_compile_options(dak_kernel_capability_ledger_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_capability_ledger_tests PRIVATE
            -Wall -Wextra -Wpedantic -Werror
        )
    endif()
    add_test(
        NAME dak-kernel-capability-ledger
        COMMAND dak_kernel_capability_ledger_tests
    )

    add_executable(dak_kernel_effect_policy_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_effect_policy.c
    )
    target_link_libraries(dak_kernel_effect_policy_tests PRIVATE dak_kernel_capability_ledger)
    if(MSVC)
        target_compile_options(dak_kernel_effect_policy_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_effect_policy_tests PRIVATE
            -Wall -Wextra -Wpedantic -Werror
        )
    endif()
    add_test(NAME dak-kernel-effect-policy COMMAND dak_kernel_effect_policy_tests)
endif()

if(DAK_CAPABILITY_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_kernel_capability_ledger PUBLIC
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_kernel_capability_ledger PUBLIC
            -fsanitize=address,undefined
        )
        target_compile_options(dak_kernel_ipc_ring PUBLIC
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_kernel_ipc_ring PUBLIC
            -fsanitize=address,undefined
        )
        if(BUILD_TESTING)
            target_compile_options(dak_kernel_ipc_ring_tests PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(dak_kernel_ipc_ring_tests PRIVATE
                -fsanitize=address,undefined
            )
        endif()
        if(BUILD_TESTING)
            target_compile_options(dak_kernel_capability_ledger_tests PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(dak_kernel_capability_ledger_tests PRIVATE
                -fsanitize=address,undefined
            )
        endif()
    else()
        message(FATAL_ERROR "Sanitizers require GCC or Clang")
    endif()
endif()
