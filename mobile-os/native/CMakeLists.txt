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

if(DAK_MOBILE_POLICY_BUILD_TESTS)
    enable_testing()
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
