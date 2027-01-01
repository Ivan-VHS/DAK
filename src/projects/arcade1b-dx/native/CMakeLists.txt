cmake_minimum_required(VERSION 3.21)
project(DakArcade1BDX VERSION 2.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DAK_ARCADE1B_ENABLE_SANITIZERS
       "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(DAK_ARCADE1B_BUILD_APPS
       "Build the two fused native games" ON)

# This project lives under src/projects/arcade1b-dx/native. Keep every source
# and test path anchored to the real repository root after DAK's root-layout move.
get_filename_component(DAK_REPOSITORY_ROOT
    "${CMAKE_CURRENT_LIST_DIR}/../../../.." ABSOLUTE)
set(DAK_SOURCE_DIR "${DAK_REPOSITORY_ROOT}/src")
set(DAK_INCLUDE_DIR "${DAK_SOURCE_DIR}/include")
set(ARCADE1B_CORE_SOURCE "${DAK_SOURCE_DIR}/arcade1b.c")
set(ARCADE1B_FUSION_SOURCE "${DAK_SOURCE_DIR}/arcade1b_fusion.c")
set(ARCADE1B_CORE_HEADER "${DAK_INCLUDE_DIR}/dak/arcade1b/arcade1b.h")
set(ARCADE1B_FUSION_HEADER "${DAK_INCLUDE_DIR}/dak/arcade1b/fusion.h")

foreach(required_file IN ITEMS
        "${ARCADE1B_CORE_SOURCE}"
        "${ARCADE1B_FUSION_SOURCE}"
        "${ARCADE1B_CORE_HEADER}"
        "${ARCADE1B_FUSION_HEADER}")
    if(NOT EXISTS "${required_file}")
        message(FATAL_ERROR "Rift Warden source contract is missing: ${required_file}")
    endif()
endforeach()

# Preserve the legacy C ABI while both current games use the shared,
# deterministic C11 orbital simulation.
add_library(dak_arcade1b_core STATIC
    "${ARCADE1B_CORE_SOURCE}"
    "${ARCADE1B_CORE_HEADER}"
)
target_include_directories(dak_arcade1b_core PUBLIC "${DAK_INCLUDE_DIR}")
set_target_properties(dak_arcade1b_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

add_library(dak_arcade1b_dx SHARED
    "${ARCADE1B_CORE_SOURCE}"
    "${ARCADE1B_CORE_HEADER}"
)
target_compile_definitions(dak_arcade1b_dx PRIVATE DAK_ARCADE1B_BUILD_DLL)
target_include_directories(dak_arcade1b_dx PUBLIC "${DAK_INCLUDE_DIR}")
set_target_properties(dak_arcade1b_dx PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

add_library(dak_fused_games STATIC
    "${ARCADE1B_FUSION_SOURCE}"
    "${ARCADE1B_FUSION_HEADER}"
)
target_include_directories(dak_fused_games PUBLIC "${DAK_INCLUDE_DIR}")
set_target_properties(dak_fused_games PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

set(DAK_ARCADE_TARGETS
    dak_arcade1b_core
    dak_arcade1b_dx
    dak_fused_games
)

foreach(target IN LISTS DAK_ARCADE_TARGETS)
    if(MSVC)
        target_compile_options("${target}" PRIVATE /W4 /sdl)
    else()
        target_compile_options("${target}" PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
endforeach()

if(DAK_ARCADE1B_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        foreach(target IN LISTS DAK_ARCADE_TARGETS)
            target_compile_options("${target}" PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options("${target}" INTERFACE -fsanitize=address,undefined)
        endforeach()
    else()
        message(FATAL_ERROR "Sanitizers require GCC or Clang")
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(dak_arcade1b_dx_tests
        "${DAK_REPOSITORY_ROOT}/tests/test_arcade1b.c"
    )
    target_link_libraries(dak_arcade1b_dx_tests PRIVATE dak_arcade1b_core)

    add_executable(dak_arcade1b_fusion_tests
        "${DAK_REPOSITORY_ROOT}/tests/test_arcade1b_fusion.c"
    )
    target_link_libraries(dak_arcade1b_fusion_tests PRIVATE dak_fused_games)

    foreach(target IN ITEMS dak_arcade1b_dx_tests dak_arcade1b_fusion_tests)
        set_target_properties("${target}" PROPERTIES
            C_STANDARD 11
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options("${target}" PRIVATE /W4 /sdl)
        else()
            target_compile_options("${target}" PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow
            )
        endif()
        if(DAK_ARCADE1B_ENABLE_SANITIZERS)
            target_compile_options("${target}" PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options("${target}" PRIVATE -fsanitize=address,undefined)
        endif()
    endforeach()

    add_test(NAME dak-arcade1b-dx-core COMMAND dak_arcade1b_dx_tests)
    add_test(NAME dak-arcade1b-fused-core COMMAND dak_arcade1b_fusion_tests)
endif()

if(DAK_ARCADE1B_BUILD_APPS)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets)

    function(add_fused_game target game_kind game_title)
        add_executable(${target} fused_game_host.cpp)
        target_link_libraries(${target} PRIVATE Qt6::Widgets dak_fused_games)
        target_compile_features(${target} PRIVATE cxx_std_17)
        target_compile_definitions(${target} PRIVATE
            DAK_FUSION_GAME_KIND=${game_kind}
            "DAK_FUSION_GAME_NAME=\"${game_title}\""
        )
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
        else()
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        install(TARGETS ${target} RUNTIME DESTINATION release/bin)
        if(BUILD_TESTING)
            add_test(NAME ${target}-smoke COMMAND ${target} --self-test)
            set_tests_properties(${target}-smoke PROPERTIES
                ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                TIMEOUT 20
            )
        endif()
    endfunction()

    add_fused_game(aether_relay 1 "Aether Relay")
    add_fused_game(rift_warden 2 "Rift Warden")
endif()

install(TARGETS dak_arcade1b_dx dak_arcade1b_core dak_fused_games
    RUNTIME DESTINATION release/bin
    LIBRARY DESTINATION release/lib
    ARCHIVE DESTINATION release/lib
)
install(DIRECTORY "${DAK_INCLUDE_DIR}/dak/arcade1b" DESTINATION release/include)
