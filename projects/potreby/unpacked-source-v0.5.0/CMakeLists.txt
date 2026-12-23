cmake_minimum_required(VERSION 3.20)
project(Potreby VERSION 0.7.0 LANGUAGES CXX)

include(CTest)
include(GNUInstallDirs)
find_package(X11 REQUIRED)
find_package(PNG REQUIRED)

option(POTREBY_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_executable(potreby source/main.cpp)
target_compile_features(potreby PRIVATE cxx_std_20)
target_include_directories(potreby PRIVATE ${X11_INCLUDE_DIR})
target_link_libraries(potreby PRIVATE ${X11_LIBRARIES} PNG::PNG)
target_compile_definitions(potreby PRIVATE
    POTREBY_VERSION="${PROJECT_VERSION}"
    POTREBY_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters")

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(potreby PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    if(POTREBY_ENABLE_SANITIZERS)
        target_compile_options(potreby PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(potreby PRIVATE -fsanitize=address,undefined)
    endif()
elseif(POTREBY_ENABLE_SANITIZERS)
    message(FATAL_ERROR "POTREBY_ENABLE_SANITIZERS requires GCC or Clang")
endif()

# Keep build products out of the source tree. This makes parallel CI jobs and
# source archives reproducible and leaves installation to GNUInstallDirs.
set_target_properties(potreby PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin")

if(BUILD_TESTING)
    add_test(NAME potreby.self-test COMMAND potreby --self-test)
    add_test(NAME potreby.cli-help COMMAND potreby --help)
    add_test(NAME potreby.cli-version COMMAND potreby --version)
    add_test(NAME potreby.asset-audit COMMAND potreby --asset-audit)
endif()

install(TARGETS potreby RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES
    assets/fighters/fighters_atlas.png
    assets/fighters/fighter-art-index.json
    DESTINATION ${CMAKE_INSTALL_DATADIR}/potreby/fighters)
install(FILES
    data/fighters.v1.json
    data/arenas.v1.json
    data/arena-campaign.v1.json
    data/final-ray-zone.v1.json
    project.json
    DESTINATION ${CMAKE_INSTALL_DATADIR}/potreby)
install(FILES README.md DESTINATION ${CMAKE_INSTALL_DOCDIR})
