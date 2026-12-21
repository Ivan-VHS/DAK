cmake_minimum_required(VERSION 3.22)
project(DAKMobileKernelCore VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DAK_MOBILE_CORE_TESTS "Build portable DAK Mobile core tests" ON)
option(DAK_MOBILE_CORE_SANITIZERS "Enable ASan and UBSan on host tests" OFF)

add_library(dak_mobile_kernel_core STATIC
    src/status.c
    src/arena.c
    src/ring.c
    src/capability.c
    src/inspector.c
)
target_include_directories(dak_mobile_kernel_core PUBLIC include)

if(MSVC)
    target_compile_options(dak_mobile_kernel_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_mobile_kernel_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wstrict-prototypes
    )
endif()

if(DAK_MOBILE_CORE_TESTS AND NOT ANDROID)
    enable_testing()
    add_executable(dak_mobile_kernel_core_tests tests/test_mobile_core.c)
    target_link_libraries(dak_mobile_kernel_core_tests PRIVATE dak_mobile_kernel_core)
    if(MSVC)
        target_compile_options(dak_mobile_kernel_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mobile_kernel_core_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wstrict-prototypes
        )
    endif()
    if(DAK_MOBILE_CORE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_mobile_kernel_core PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_compile_options(dak_mobile_kernel_core_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_mobile_kernel_core_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-mobile-kernel-core COMMAND dak_mobile_kernel_core_tests)
endif()
