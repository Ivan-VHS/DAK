cmake_minimum_required(VERSION 3.21)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(dak_upgrade LANGUAGES C)
    include(CTest)
endif()

add_library(dak_upgrade STATIC
    dak_upgrade.c
    dak_rollback.c
    dak_sched.c
    dak_guard.c
    dak_ui_tri.c
)
target_include_directories(dak_upgrade PUBLIC .)
set_target_properties(dak_upgrade PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(dak_upgrade PRIVATE /W4 /WX /sdl)
else()
    target_compile_options(dak_upgrade PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_upgrade_tests tests/test_dak_upgrade.c)
    target_link_libraries(dak_upgrade_tests PRIVATE dak_upgrade)
    target_compile_features(dak_upgrade_tests PRIVATE c_std_17)
    if(MSVC)
        target_compile_options(dak_upgrade_tests PRIVATE /W4 /WX /sdl)
    else()
        target_compile_options(dak_upgrade_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-upgrade-contracts COMMAND dak_upgrade_tests)
endif()

if(WIN32)
    add_executable(dak_win32_harness WIN32 dak_win32_harness.c)
    target_link_libraries(dak_win32_harness PRIVATE dak_upgrade user32 gdi32)
    target_compile_features(dak_win32_harness PRIVATE c_std_17)
    set_target_properties(dak_win32_harness PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_win32_harness PRIVATE /W4 /WX /sdl)
    else()
        target_compile_options(dak_win32_harness PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
endif()
