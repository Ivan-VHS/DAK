cmake_minimum_required(VERSION 3.20)
project(Potreby VERSION 0.2.0 LANGUAGES CXX)

include(CTest)
find_package(X11 REQUIRED)

# Keep the recovered upstream snapshot as a compact, byte-preserved archive.
# CMake extracts it into the build tree; generated build files never modify source assets.
set(POTREBY_SOURCE_ARCHIVE
    "${CMAKE_CURRENT_SOURCE_DIR}/source/potreby-0.2.0-recovered.tar.gz")
set(POTREBY_EXTRACT_DIR "${CMAKE_CURRENT_BINARY_DIR}/recovered-source")
set(POTREBY_MAIN_SOURCE
    "${POTREBY_EXTRACT_DIR}/potreby_0.2.0_recovered.cpp")

if(NOT EXISTS "${POTREBY_SOURCE_ARCHIVE}")
    message(FATAL_ERROR "Missing recovered game source archive: ${POTREBY_SOURCE_ARCHIVE}")
endif()

file(SHA256 "${POTREBY_SOURCE_ARCHIVE}" POTREBY_SOURCE_ARCHIVE_SHA256)
set(POTREBY_EXPECTED_SOURCE_SHA256
    "64f1760da65e6fa886112b922a2af0d9559691e6fa96113d183a537c6edf66fe")
if(NOT POTREBY_SOURCE_ARCHIVE_SHA256 STREQUAL POTREBY_EXPECTED_SOURCE_SHA256)
    message(FATAL_ERROR "Recovered source archive hash mismatch: ${POTREBY_SOURCE_ARCHIVE_SHA256}")
endif()

file(ARCHIVE_EXTRACT
    INPUT "${POTREBY_SOURCE_ARCHIVE}"
    DESTINATION "${POTREBY_EXTRACT_DIR}")

if(NOT EXISTS "${POTREBY_MAIN_SOURCE}")
    message(FATAL_ERROR "The recovered source archive does not contain ${POTREBY_MAIN_SOURCE}")
endif()

add_executable(potreby "${POTREBY_MAIN_SOURCE}")
target_compile_features(potreby PRIVATE cxx_std_20)
target_include_directories(potreby PRIVATE ${X11_INCLUDE_DIR})
target_link_libraries(potreby PRIVATE ${X11_LIBRARIES})
target_compile_definitions(potreby PRIVATE POTREBY_VERSION="${PROJECT_VERSION}-recovered")

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(potreby PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
endif()

# Mora's package-contained launcher resolves this path from the DAK repository root.
set(POTREBY_RUNTIME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/release/bin")
set_target_properties(potreby PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${POTREBY_RUNTIME_DIR}")

if(BUILD_TESTING)
    add_test(NAME potreby.self-test COMMAND potreby --self-test)
    add_test(NAME potreby.cli-help COMMAND potreby --help)
    add_test(NAME potreby.cli-version COMMAND potreby --version)
endif()

install(TARGETS potreby RUNTIME DESTINATION bin)
