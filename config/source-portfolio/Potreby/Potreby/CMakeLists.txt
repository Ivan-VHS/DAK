cmake_minimum_required(VERSION 3.20)

project(Potreby
    VERSION 0.1.0
    DESCRIPTION "Fighting game prototype for DAK"
    LANGUAGES CXX
)

option(POTREBY_BUILD_TESTS "Build Potreby tests" ON)
option(POTREBY_BUILD_DEMO "Build the command-line combat demo" ON)

add_library(potreby_core
    src/combat_simulation.cpp
)

add_library(Potreby::Core ALIAS potreby_core)

target_include_directories(potreby_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(potreby_core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(potreby_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(potreby_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(POTREBY_BUILD_DEMO)
    add_executable(potreby_demo src/main.cpp)
    target_link_libraries(potreby_demo PRIVATE Potreby::Core)
endif()

if(POTREBY_BUILD_TESTS)
    enable_testing()
    add_executable(potreby_tests tests/combat_tests.cpp)
    target_link_libraries(potreby_tests PRIVATE Potreby::Core)
    add_test(NAME potreby_combat_tests COMMAND potreby_tests)
endif()
