cmake_minimum_required(VERSION 3.21)
project(DuckNativeSystemAdapters VERSION 1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT TARGET dak_reaper_system_abi)
    add_library(dak_reaper_system_abi STATIC
        ../../native/reaper/src/system.c
    )
    target_include_directories(dak_reaper_system_abi PUBLIC
        ../../native/reaper/include
    )
endif()

add_library(dak_native_system_adapter STATIC
    src/system_adapter_posix.c
    src/diagnostics_redact.c
)
target_include_directories(dak_native_system_adapter PUBLIC
    include
    ../../native/reaper/include
)
target_link_libraries(dak_native_system_adapter PUBLIC dak_reaper_system_abi)
if(MSVC)
    target_compile_options(dak_native_system_adapter PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_native_system_adapter PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

include(CTest)
if(BUILD_TESTING AND UNIX)
    add_executable(dak_native_system_adapter_tests
        tests/test_native_system_adapter.c
    )
    target_link_libraries(dak_native_system_adapter_tests PRIVATE dak_native_system_adapter)
    if(MSVC)
        target_compile_options(dak_native_system_adapter_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_native_system_adapter_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-native-system-adapters COMMAND dak_native_system_adapter_tests)
endif()
