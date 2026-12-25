cmake_minimum_required(VERSION 3.21)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(DAKInstaller LANGUAGES C)
    include(CTest)
    option(DAK_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
    add_library(dak_dualboot_installer STATIC dualboot.c dualboot_ui.c)
    target_include_directories(dak_dualboot_installer PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../../include
    )
    set_target_properties(dak_dualboot_installer PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    )
    target_compile_options(dak_dualboot_installer PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_dualboot_installer PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_dualboot_installer INTERFACE
            -fsanitize=address,undefined
        )
    endif()
    if(BUILD_TESTING)
        add_executable(dak_dualboot_installer_tests tests/test_dualboot.c)
        target_link_libraries(dak_dualboot_installer_tests PRIVATE dak_dualboot_installer)
        add_test(NAME dak-dualboot-installer COMMAND dak_dualboot_installer_tests)
    endif()
    return()
endif()

add_library(dak_installer_core STATIC
    installer.c
    storage_manager.c
    ui.c
)
target_include_directories(dak_installer_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)
set_target_properties(dak_installer_core PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)

add_library(dak_dualboot_installer STATIC
    dualboot.c
    dualboot_ui.c
)
target_include_directories(dak_dualboot_installer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)
set_target_properties(dak_dualboot_installer PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)

add_library(dak_installer_safety_core STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/installer_safety.c
)
target_include_directories(dak_installer_safety_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)
set_target_properties(dak_installer_safety_core PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)

foreach(target dak_installer_core dak_dualboot_installer dak_installer_safety_core)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /sdl)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(${target} INTERFACE -fsanitize=address,undefined)
    endif()
endforeach()

add_executable(dak-installer-tui tui_main.c)
target_link_libraries(dak-installer-tui PRIVATE dak_installer_core)

if(BUILD_TESTING)
    add_executable(dak_installer_contract_tests tests/test_installer.c)
    target_link_libraries(dak_installer_contract_tests PRIVATE dak_installer_core)
    add_test(NAME dak-installer-contracts COMMAND dak_installer_contract_tests)

    add_executable(dak_dualboot_installer_tests tests/test_dualboot.c)
    target_link_libraries(dak_dualboot_installer_tests PRIVATE dak_dualboot_installer)
    add_test(NAME dak-dualboot-installer COMMAND dak_dualboot_installer_tests)

    add_executable(dak_installer_safety_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_installer_safety.c
    )
    target_link_libraries(dak_installer_safety_tests PRIVATE dak_installer_safety_core)
    add_test(NAME dak-installer-safety COMMAND dak_installer_safety_tests)
endif()
