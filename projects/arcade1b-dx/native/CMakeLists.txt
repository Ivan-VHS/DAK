cmake_minimum_required(VERSION 3.21)
project(DakArcade1BDX LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DAK_ARCADE1B_ENABLE_SANITIZERS
       "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_library(dak_arcade1b_dx SHARED
    ../../../src/arcade1b.c
    ../../../include/dak/arcade1b/arcade1b.h
)
target_compile_definitions(dak_arcade1b_dx PRIVATE DAK_ARCADE1B_BUILD_DLL)
target_include_directories(dak_arcade1b_dx PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/../../../include
)

if(MSVC)
    target_compile_options(dak_arcade1b_dx PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_arcade1b_dx PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(DAK_ARCADE1B_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_arcade1b_dx PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_arcade1b_dx INTERFACE
            -fsanitize=address,undefined
        )
    else()
        message(FATAL_ERROR "Sanitizers require GCC or Clang")
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(dak_arcade1b_dx_tests
        ../../../tests/test_arcade1b.c
    )
    target_link_libraries(dak_arcade1b_dx_tests PRIVATE dak_arcade1b_dx)
    set_target_properties(dak_arcade1b_dx_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_arcade1b_dx_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_arcade1b_dx_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(DAK_ARCADE1B_ENABLE_SANITIZERS)
        target_compile_options(dak_arcade1b_dx_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_arcade1b_dx_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-arcade1b-dx-core COMMAND dak_arcade1b_dx_tests)
endif()
