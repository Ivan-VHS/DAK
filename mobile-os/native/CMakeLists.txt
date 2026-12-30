cmake_minimum_required(VERSION 3.22)
project(DAKMobilePolicy VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DAK_MOBILE_POLICY_BUILD_TESTS "Build DAK Mobile policy contract tests" ON)
option(DAK_MOBILE_POLICY_ENABLE_SANITIZERS "Enable address and undefined-behavior sanitizers" OFF)

add_library(dak_mobile_policy STATIC
    src/mobile_policy.c
    include/dak/mobile_policy.h
)
target_include_directories(dak_mobile_policy PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(dak_mobile_policy PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

if(MSVC)
    target_compile_options(dak_mobile_policy PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_mobile_policy PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(DAK_MOBILE_POLICY_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_mobile_policy PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_mobile_policy INTERFACE -fsanitize=address,undefined)
    else()
        message(FATAL_ERROR "DAK_MOBILE_POLICY_ENABLE_SANITIZERS requires GCC or Clang")
    endif()
endif()


# Shared, fail-closed target selection for DAK desktop and ANTHEM delivery.
add_library(dak_delivery_gate STATIC
    src/delivery_gate.c
    include/dak/delivery_gate.h
)
target_include_directories(dak_delivery_gate PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(dak_delivery_gate PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(MSVC)
    target_compile_options(dak_delivery_gate PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_delivery_gate PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_MOBILE_POLICY_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_delivery_gate PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_delivery_gate INTERFACE -fsanitize=address,undefined)
endif()

if(DAK_MOBILE_POLICY_BUILD_TESTS)
    enable_testing()

    add_executable(dak_delivery_gate_tests tests/test_delivery_gate.c)
    target_link_libraries(dak_delivery_gate_tests PRIVATE dak_delivery_gate)
    set_target_properties(dak_delivery_gate_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_delivery_gate_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_delivery_gate_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_MOBILE_POLICY_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_delivery_gate_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_delivery_gate_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-delivery-gate-contracts COMMAND dak_delivery_gate_tests)

    add_executable(dak_mobile_policy_tests tests/test_mobile_policy.c)
    target_link_libraries(dak_mobile_policy_tests PRIVATE dak_mobile_policy)
    set_target_properties(dak_mobile_policy_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_mobile_policy_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mobile_policy_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_MOBILE_POLICY_ENABLE_SANITIZERS)
        target_compile_options(dak_mobile_policy_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_mobile_policy_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-mobile-policy-contracts COMMAND dak_mobile_policy_tests)
endif()

# Portable C11 implementation of the uploaded ANTHEM kernel/service contracts.
add_library(dak_anthem_core STATIC
    src/anthem_core.c
    include/dak/anthem_core.h
)
target_include_directories(dak_anthem_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(dak_anthem_core PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(MSVC)
    target_compile_options(dak_anthem_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_anthem_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_MOBILE_POLICY_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_anthem_core PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_anthem_core INTERFACE -fsanitize=address,undefined)
endif()
if(DAK_MOBILE_POLICY_BUILD_TESTS)
    add_executable(dak_anthem_core_tests tests/test_anthem_core.c)
    target_link_libraries(dak_anthem_core_tests PRIVATE dak_anthem_core)
    set_target_properties(dak_anthem_core_tests PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(dak_anthem_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_anthem_core_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    if(DAK_MOBILE_POLICY_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_anthem_core_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_anthem_core_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-anthem-core-contracts COMMAND dak_anthem_core_tests)
endif()

# Bounded no-hidden-heap primitives: fixed page pool, scheduler, SPSC IPC, arena.
add_library(dak_anthem_runtime STATIC
    src/anthem_runtime.c
    include/dak/anthem_runtime.h
)
target_include_directories(dak_anthem_runtime PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(dak_anthem_runtime PUBLIC dak_anthem_core)
set_target_properties(dak_anthem_runtime PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(MSVC)
    target_compile_options(dak_anthem_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_anthem_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()
if(DAK_MOBILE_POLICY_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_anthem_runtime PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_anthem_runtime INTERFACE -fsanitize=address,undefined)
endif()
if(DAK_MOBILE_POLICY_BUILD_TESTS)
    add_executable(dak_anthem_runtime_tests tests/test_anthem_runtime.c)
    target_link_libraries(dak_anthem_runtime_tests PRIVATE dak_anthem_runtime)
    set_target_properties(dak_anthem_runtime_tests PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(dak_anthem_runtime_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_anthem_runtime_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    if(DAK_MOBILE_POLICY_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_anthem_runtime_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_anthem_runtime_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-anthem-runtime-contracts COMMAND dak_anthem_runtime_tests)
endif()

# Shared local IPC framing and capability envelope used by desktop/mobile adapters.
add_library(dak_anthem_bus STATIC
    src/anthem_bus.c
    include/dak_anthem_bus.h
)
target_include_directories(dak_anthem_bus PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(dak_anthem_bus PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(MSVC)
    target_compile_options(dak_anthem_bus PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_anthem_bus PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(DAK_MOBILE_POLICY_BUILD_TESTS AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(dak_anthem_bus_tests tests/test_anthem_bus.c)
    target_link_libraries(dak_anthem_bus_tests PRIVATE dak_anthem_bus)
    if(MSVC)
        target_compile_options(dak_anthem_bus_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_anthem_bus_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-anthem-bus-protocol COMMAND dak_anthem_bus_tests)
endif()
