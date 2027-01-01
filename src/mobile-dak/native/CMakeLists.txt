cmake_minimum_required(VERSION 3.22.1)
project(DakContinuumState VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DAK_CONTINUUM_BUILD_TESTS "Build the native continuum state tests" ON)

# Bounded, fixed-storage session authorization shared by mobile native hosts.
add_library(dak_mobile_capability STATIC
    src/capability.c
    include/dak/mobile/capability.h
)
target_include_directories(dak_mobile_capability PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(dak_mobile_capability PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(dak_mobile_capability PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_mobile_capability PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

set(REAPER_BUILD_TESTS OFF)
set(VENTU_BUILD_DESKTOP OFF)
set(VENTU_BUILD_TESTS OFF)
get_filename_component(DAK_REPOSITORY_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(PYTYLIKI_SOURCE_DIR "${DAK_REPOSITORY_ROOT}/projects/pytyliki/src")

# The shared OS policy/runtime/IPC core is the single source used by both
# the desktop-native and Android-native frontends.
set(DAK_MOBILE_POLICY_BUILD_TESTS OFF CACHE BOOL
    "Run shared OS core tests from the dedicated mobile-os/native build" FORCE
)
add_subdirectory(
    "${DAK_REPOSITORY_ROOT}/mobile-os/native"
    "${CMAKE_CURRENT_BINARY_DIR}/mobile-system-core"
)

add_library(dak_pytyliki_processor STATIC
    "${PYTYLIKI_SOURCE_DIR}/core.c"
    "${PYTYLIKI_SOURCE_DIR}/processor.c"
)
target_include_directories(dak_pytyliki_processor PUBLIC "${PYTYLIKI_SOURCE_DIR}")
if(UNIX)
    target_link_libraries(dak_pytyliki_processor PUBLIC m)
endif()

add_library(dak_kaskad_k3 STATIC
    third_party/pytyliki-k3/k3.c
    third_party/pytyliki-k3/k3.h
)
target_include_directories(dak_kaskad_k3 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/pytyliki-k3")
set_target_properties(dak_pytyliki_processor dak_kaskad_k3 PROPERTIES POSITION_INDEPENDENT_CODE ON)

# MEMENTO owns RIFT record semantics and Capsule persistence. Keep the upstream
# C11 implementation as a bounded, local-only mobile adapter.
add_library(dak_memento_rift STATIC
    third_party/memento-rift/src/rift.c
    third_party/memento-rift/src/capsule.c
    third_party/memento-rift/include/memento/rift.h
)
target_include_directories(dak_memento_rift PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/memento-rift/include"
)
set_target_properties(dak_memento_rift PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(UNIX)
    target_link_libraries(dak_memento_rift PUBLIC m)
endif()
if(MSVC)
    target_compile_options(dak_memento_rift PRIVATE /W4 /sdl /utf-8)
else()
    target_compile_options(dak_memento_rift PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

add_subdirectory(
    "${DAK_REPOSITORY_ROOT}/projects/reaper"
    "${CMAKE_CURRENT_BINARY_DIR}/reaper"
    EXCLUDE_FROM_ALL
)
unset(REAPER_BUILD_TESTS)

add_subdirectory(
    "${DAK_REPOSITORY_ROOT}/projects/ventusample"
    "${CMAKE_CURRENT_BINARY_DIR}/ventusample"
    EXCLUDE_FROM_ALL
)
unset(VENTU_BUILD_DESKTOP)
unset(VENTU_BUILD_TESTS)

foreach(_ventu_target IN ITEMS
    ventusample_core
    ventusample_spatial_audio
    ventusample_pytyliki_dsp
    ventusample_occasion_planner
    ventusample_atomic_quantum
    ventusample_careguard
    ventusample_audio_telemetry
    ventusample_budget_planner
    ventusample_stochastic_router
    ventusample_audio_evidence
)
    if(TARGET ${_ventu_target})
        set_target_properties(${_ventu_target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    endif()
endforeach()

set(MEMENTO_RIFT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/memento-rift")
add_library(dak_memento_rift STATIC
    "${MEMENTO_RIFT_DIR}/src/rift.c"
    "${MEMENTO_RIFT_DIR}/src/capsule.c"
    "${MEMENTO_RIFT_DIR}/include/memento/rift.h"
)
target_include_directories(dak_memento_rift PUBLIC "${MEMENTO_RIFT_DIR}/include")
set_target_properties(dak_memento_rift PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(NOT MSVC)
    target_compile_options(dak_memento_rift PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    target_link_libraries(dak_memento_rift PUBLIC m)
else()
    target_compile_options(dak_memento_rift PRIVATE /W4 /sdl)
endif()

add_library(dak_continuum_state STATIC
    src/continuum_state.c
    src/repository_adapters.c
    src/anthem_visual.c
    src/shell_session.c
    include/dak/continuum_state.h
    include/dak/repository_adapters.h
    include/dak/anthem_visual.h
    include/dak/shell_session.h
)
target_include_directories(dak_continuum_state
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(dak_continuum_state
    PUBLIC
        dak_pytyliki_processor
        dak_kaskad_k3
        reaper_ffi
        dak_mobile_policy
        dak_anthem_core
        dak_anthem_runtime
        dak_anthem_bus
)
target_include_directories(dak_continuum_state
    PRIVATE "${DAK_REPOSITORY_ROOT}/projects/reaper/include"
)
set_target_properties(dak_continuum_state PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

add_library(dak_ventusample_adapter STATIC
    src/ventusample_adapter.cpp
    include/dak/ventusample_adapter.h
)
target_include_directories(dak_ventusample_adapter
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${DAK_REPOSITORY_ROOT}/projects/ventusample/src"
            "${DAK_REPOSITORY_ROOT}/projects/ventusample/src/native_dsp"
)
target_link_libraries(dak_ventusample_adapter
    PUBLIC dak_continuum_state ventusample_core ventusample_spatial_audio
)
target_compile_features(dak_ventusample_adapter PUBLIC cxx_std_20)
set_target_properties(dak_ventusample_adapter PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(dak_ventusample_adapter PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak_ventusample_adapter PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(MSVC)
    target_compile_options(dak_pytyliki_processor PRIVATE /W4 /sdl)
    target_compile_options(dak_continuum_state PRIVATE /W4 /sdl /experimental:c11atomics)
else()
    target_compile_options(dak_continuum_state PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    if(UNIX)
        target_link_libraries(dak_continuum_state PUBLIC m)
    endif()
endif()

if(DAK_CONTINUUM_BUILD_TESTS AND NOT ANDROID)
    enable_testing()
    add_executable(dak_continuum_state_tests
        tests/test_continuum_state.c
    )
    target_link_libraries(dak_continuum_state_tests PRIVATE dak_continuum_state)
    target_include_directories(dak_continuum_state_tests PRIVATE
        "${DAK_REPOSITORY_ROOT}/projects/reaper/include"
    )
    if(MSVC)
        target_compile_options(dak_continuum_state_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_continuum_state_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-continuum-state COMMAND dak_continuum_state_tests)

    add_executable(dak_anthem_visual_tests
        tests/test_anthem_visual.c
    )
    target_link_libraries(dak_anthem_visual_tests PRIVATE dak_continuum_state)
    if(MSVC)
        target_compile_options(dak_anthem_visual_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_anthem_visual_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-anthem-blackline-visual-contract COMMAND dak_anthem_visual_tests)

    add_executable(dak_shell_session_tests
        tests/test_shell_session.c
    )
    target_link_libraries(dak_shell_session_tests PRIVATE dak_continuum_state)
    if(MSVC)
        target_compile_options(dak_shell_session_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_shell_session_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    add_test(NAME dak-shell-session-contract COMMAND dak_shell_session_tests)

    add_executable(dak_ventusample_adapter_tests
        tests/test_ventusample_adapter.cpp
    )
    target_link_libraries(dak_ventusample_adapter_tests PRIVATE dak_ventusample_adapter)
    add_test(NAME dak-ventusample-offline-preview COMMAND dak_ventusample_adapter_tests)

    add_executable(dak_memento_rift_tests
        third_party/memento-rift/tests/test_rift.c
    )
    target_link_libraries(dak_memento_rift_tests PRIVATE dak_memento_rift)
    add_test(NAME dak-memento-rift-contracts COMMAND dak_memento_rift_tests)

    add_executable(dak_memento_capsule_tests
        third_party/memento-rift/tests/test_capsule.c
    )
    target_link_libraries(dak_memento_capsule_tests PRIVATE dak_memento_rift)
    add_test(NAME dak-memento-capsule-persistence COMMAND dak_memento_capsule_tests)
    set_tests_properties(dak-memento-capsule-persistence PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    )
endif()
