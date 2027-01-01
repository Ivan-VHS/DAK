cmake_minimum_required(VERSION 3.21)
project(DAKRepositoryWorkspace VERSION 1.0.0 LANGUAGES CXX)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets)
set(CMAKE_AUTORCC ON)
include(CTest)

add_executable(dak-repository-workspace
    src/main.cpp
    src/repository_catalog.cpp
    src/repository_workspace_window.cpp
    include/repository_catalog.hpp
    include/repository_workspace_window.hpp
    resources/repository_workspace.qrc
)
target_include_directories(dak-repository-workspace PRIVATE include)
target_link_libraries(dak-repository-workspace PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
target_compile_features(dak-repository-workspace PRIVATE cxx_std_20)
target_compile_definitions(dak-repository-workspace PRIVATE DAK_REPOSITORY_WORKSPACE_VERSION="1.0.0")

if(MSVC)
    target_compile_options(dak-repository-workspace PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(dak-repository-workspace PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(dak-repository-workspace-tests
        tests/repository_catalog_tests.cpp
        src/repository_catalog.cpp
        include/repository_catalog.hpp
    )
    target_include_directories(dak-repository-workspace-tests PRIVATE include)
    target_link_libraries(dak-repository-workspace-tests PRIVATE Qt6::Core)
    target_compile_features(dak-repository-workspace-tests PRIVATE cxx_std_20)
    target_compile_definitions(dak-repository-workspace-tests PRIVATE
        DAK_REPOSITORY_CATALOG_FILE="${CMAKE_CURRENT_SOURCE_DIR}/data/repositories.json"
    )
    if(MSVC)
        target_compile_options(dak-repository-workspace-tests PRIVATE /W4 /permissive- /EHsc)
    else()
        target_compile_options(dak-repository-workspace-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-repository-workspace-catalog COMMAND dak-repository-workspace-tests)
endif()

install(TARGETS dak-repository-workspace RUNTIME DESTINATION release/bin)
install(FILES data/repositories.json DESTINATION release/share/dak/repository-workspace)
