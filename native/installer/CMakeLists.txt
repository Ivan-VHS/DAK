cmake_minimum_required(VERSION 3.21)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(DAKInstaller LANGUAGES C)
    include(CTest)
    option(DAK_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
endif()

add_library(dak_dualboot_installer STATIC dualboot.c dualboot_ui.c)
target_include_directories(dak_dualboot_installer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)
set_target_properties(dak_dualboot_installer PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_dualboot_installer PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_dualboot_installer PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_dualboot_installer PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_dualboot_installer INTERFACE -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_dualboot_installer_tests tests/test_dualboot.c)
    target_link_libraries(dak_dualboot_installer_tests PRIVATE dak_dualboot_installer)
    if(MSVC)
        target_compile_options(dak_dualboot_installer_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_dualboot_installer_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_dualboot_installer_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_dualboot_installer_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-dualboot-installer COMMAND dak_dualboot_installer_tests)
endif()
