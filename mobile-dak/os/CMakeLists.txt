cmake_minimum_required(VERSION 3.22)
project(DakAnthemOsCore VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DAK_ANTHEM_OS_BUILD_TESTS "Build DAK ANTHEM Linux OS core tests" ON)

add_library(dak_anthem_bus STATIC
    src/anthem_bus.c
    include/dak_anthem_bus.h
)
target_include_directories(dak_anthem_bus PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(dak_anthem_bus PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    target_compile_options(dak_anthem_bus PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_anthem_bus PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(DAK_ANTHEM_OS_BUILD_TESTS)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "DAK ANTHEM Linux OS core tests require a Linux host")
    endif()
    enable_testing()
    add_executable(dak_anthem_bus_tests tests/test_anthem_bus.c)
    target_link_libraries(dak_anthem_bus_tests PRIVATE dak_anthem_bus)
    if(NOT MSVC)
        target_compile_options(dak_anthem_bus_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-anthem-bus-protocol COMMAND dak_anthem_bus_tests)
endif()
