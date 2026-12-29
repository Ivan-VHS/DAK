cmake_minimum_required(VERSION 3.20)
project(Potreby VERSION 0.4.0 LANGUAGES CXX)

include(CTest)
find_package(X11 REQUIRED)

add_executable(potreby source/main.cpp)
target_compile_features(potreby PRIVATE cxx_std_20)
target_include_directories(potreby PRIVATE ${X11_INCLUDE_DIR})
target_link_libraries(potreby PRIVATE ${X11_LIBRARIES})
target_compile_definitions(potreby PRIVATE POTREBY_VERSION="${PROJECT_VERSION}")

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(potreby PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
endif()

set(POTREBY_RUNTIME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/release/bin")
set_target_properties(potreby PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${POTREBY_RUNTIME_DIR}")

if(BUILD_TESTING)
    add_test(NAME potreby.self-test COMMAND potreby --self-test)
    add_test(NAME potreby.cli-help COMMAND potreby --help)
    add_test(NAME potreby.cli-version COMMAND potreby --version)

    add_executable(potreby-offline-tests tests/offline_store_tests.cpp)
    target_compile_features(potreby-offline-tests PRIVATE cxx_std_20)
    target_include_directories(potreby-offline-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/source)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby-offline-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME potreby.offline-store COMMAND potreby-offline-tests)
endif()

install(TARGETS potreby RUNTIME DESTINATION bin)
