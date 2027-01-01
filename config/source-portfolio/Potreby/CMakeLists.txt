cmake_minimum_required(VERSION 3.20)
project(Potreby VERSION 0.4.0 LANGUAGES CXX)

include(CTest)
add_subdirectory(02-Current-Source/v0.4.0)

# Python quality gates are optional for local native-only builds, but CI and
# release workflows install Python and therefore execute every registered gate.
if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        set(POTREBY_PYTHON_TESTS
            "release-quality|tests|test_release_quality.py"
            "release-artifact-verifier|tools|test_verify_release.py"
            "ecosystem-calibration|tools|test_ecosystem_calibration.py"
            "repository-audit|tools|test_repository_audit.py"
            "installer|tests|test_install_potreby.py"
        )
        foreach(test_spec IN LISTS POTREBY_PYTHON_TESTS)
            string(REPLACE "|" ";" test_parts "${test_spec}")
            list(GET test_parts 0 test_name)
            list(GET test_parts 1 test_directory)
            list(GET test_parts 2 test_pattern)
            add_test(
                NAME "potreby.${test_name}"
                COMMAND "${Python3_EXECUTABLE}" -m unittest discover
                        -s "${test_directory}" -p "${test_pattern}" -v
            )
            set_tests_properties("potreby.${test_name}" PROPERTIES
                WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
                TIMEOUT 60
            )
        endforeach()
    endif()
endif()

set(CPACK_PACKAGE_NAME "Potreby")
set(CPACK_PACKAGE_VENDOR "Ivan-VHS")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Potreby native tactical fighting game")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
    set(POTREBY_PACKAGE_ARCH "x86_64")
else()
    set(POTREBY_PACKAGE_ARCH "${CMAKE_SYSTEM_PROCESSOR}")
endif()
set(CPACK_PACKAGE_FILE_NAME "Potreby-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${POTREBY_PACKAGE_ARCH}")
set(CPACK_GENERATOR "TGZ")
# Keep the package layout compatible with the installer: bin/ and share/ at
# the archive root, without CPack's default top-level wrapper directory.
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY FALSE)
set(CPACK_PACKAGING_INSTALL_PREFIX "/")
include(CPack)
