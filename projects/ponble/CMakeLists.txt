cmake_minimum_required(VERSION 3.16)
project(DakPonbleHostIntegration VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DAK_PONBLE_BUILD_TESTS "Build Ponble's upstream CTest suite" ON)
set(
    PONBLE_UPSTREAM_SOURCE_DIR
    "${CMAKE_CURRENT_LIST_DIR}/vendor/ponble-0.6.1"
    CACHE PATH
    "Path to the unpacked Ponble 0.6.1-alpha source tree"
)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Ponble 0.6.1-alpha currently requires a Linux host with X11.")
endif()

if(NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    message(FATAL_ERROR "This Ponble host profile is qualified only for Linux x86_64.")
endif()

if(NOT EXISTS "${PONBLE_UPSTREAM_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "Ponble source is not staged. Unpack Ponble_Source_0.6.1.zip into "
        "${CMAKE_CURRENT_LIST_DIR}/vendor/ponble-0.6.1, or set "
        "PONBLE_UPSTREAM_SOURCE_DIR to an unpacked Ponble 0.6.1-alpha source tree."
    )
endif()

if(NOT DAK_PONBLE_BUILD_TESTS)
    set(BUILD_TESTING OFF CACHE BOOL "Disable upstream Ponble tests" FORCE)
endif()

# Upstream C++20/X11 game remains an isolated user-space host target.
# No DAK kernel, compositor, driver, or privileged service is linked here.
add_subdirectory(
    "${PONBLE_UPSTREAM_SOURCE_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/ponble-upstream"
    EXCLUDE_FROM_ALL
)
