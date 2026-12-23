cmake_minimum_required(VERSION 3.22)
project(DakAnthemOsCompatibility LANGUAGES C)

# Compatibility entry point retained for existing CI and local build commands.
# The canonical mobile system core lives under mobile-os/native.
option(DAK_ANTHEM_OS_BUILD_TESTS "Build the canonical DAK mobile system core tests" ON)
get_filename_component(DAK_REPOSITORY_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

set(DAK_MOBILE_POLICY_BUILD_TESTS "${DAK_ANTHEM_OS_BUILD_TESTS}" CACHE BOOL
    "Build DAK mobile system core contract tests" FORCE
)
add_subdirectory(
    "${DAK_REPOSITORY_ROOT}/mobile-os/native"
    "${CMAKE_CURRENT_BINARY_DIR}/canonical-mobile-core"
)
