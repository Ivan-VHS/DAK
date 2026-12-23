cmake_minimum_required(VERSION 3.22.1)
project(DAKAnthemNative LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(DAK_MOBILE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../.." ABSOLUTE)
set(DAK_CONTINUUM_BUILD_TESTS OFF CACHE BOOL "Android builds use the separate host test target" FORCE)
add_subdirectory(
    "${DAK_MOBILE_ROOT}/native"
    "${CMAKE_CURRENT_BINARY_DIR}/continuum-state"
)

add_library(dak_anthem_native SHARED
    continuum_state_jni.cpp
    memento_pocket_jni.cpp
)
target_include_directories(dak_anthem_native PRIVATE
    "${DAK_MOBILE_ROOT}/native/include"
    "${DAK_MOBILE_ROOT}/../mobile-os/native/include"
)
find_library(ANDROID_LOG_LIBRARY log REQUIRED)
target_link_libraries(dak_anthem_native PRIVATE
    dak_continuum_state
    dak_ventusample_adapter
    dak_memento_rift
    dak_mobile_policy
    dak_anthem_core
    dak_anthem_runtime
    dak_anthem_bus
    ${ANDROID_LOG_LIBRARY}
)
target_compile_options(dak_anthem_native PRIVATE
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)
