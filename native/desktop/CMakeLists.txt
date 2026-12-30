add_library(dak_desktop_core STATIC
    desktop_core.c
    application_launcher.c
    system_monitor.c
    input_manager.c
    cursor_provider.c
    font_engine.c
    touchscreen_manager.c
    ${PROJECT_SOURCE_DIR}/include/dak/desktop/desktop_core.h
    ${PROJECT_SOURCE_DIR}/include/dak/desktop/application_launcher.h
    ${PROJECT_SOURCE_DIR}/include/dak/desktop/system_monitor.h
    ${PROJECT_SOURCE_DIR}/include/dak/desktop/input_manager.h
    ${PROJECT_SOURCE_DIR}/include/dak/desktop/cursor_provider.h
    ${PROJECT_SOURCE_DIR}/include/dak/desktop/font_engine.h
    ${PROJECT_SOURCE_DIR}/include/dak/desktop/touchscreen_manager.h
)
target_include_directories(dak_desktop_core PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
target_link_libraries(dak_desktop_core PUBLIC dak_input_stack)
set_target_properties(dak_desktop_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(UNIX)
    target_link_libraries(dak_desktop_core PUBLIC m)
endif()
if(MSVC)
    target_compile_options(dak_desktop_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_desktop_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_desktop_core PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_desktop_core PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_desktop_core_tests tests/test_desktop_core.c)
    target_link_libraries(dak_desktop_core_tests PRIVATE dak_desktop_core)
    set_target_properties(dak_desktop_core_tests PROPERTIES
        C_STANDARD C11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_desktop_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_desktop_core_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_desktop_core_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_desktop_core_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-native-desktop-core COMMAND dak_desktop_core_tests)

    add_executable(dak_cursor_provider_tests tests/test_cursor_provider.c)
    target_link_libraries(dak_cursor_provider_tests PRIVATE dak_desktop_core)
    set_target_properties(dak_cursor_provider_tests PROPERTIES
        C_STANDARD C11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_cursor_provider_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_cursor_provider_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_cursor_provider_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_cursor_provider_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-cursor-provider COMMAND dak_cursor_provider_tests)

    add_executable(dak_application_launcher_tests tests/test_application_launcher.c)
    target_link_libraries(dak_application_launcher_tests PRIVATE dak_desktop_core)
    set_target_properties(dak_application_launcher_tests PROPERTIES
        C_STANDARD C11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_application_launcher_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_application_launcher_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_application_launcher_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_application_launcher_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-application-launcher COMMAND dak_application_launcher_tests)

    # Remaining desktop host tests are unchanged.
    add_executable(dak_system_monitor_tests tests/test_system_monitor.c)
    target_link_libraries(dak_system_monitor_tests PRIVATE dak_desktop_core)
    set_target_properties(dak_system_monitor_tests PROPERTIES
        C_STANDARD C11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_system_monitor_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_system_monitor_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_system_monitor_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_system_monitor_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-system-monitor COMMAND dak_system_monitor_tests)

    add_executable(dak_input_manager_tests tests/test_input_manager.c)
    target_link_libraries(dak_input_manager_tests PRIVATE dak_desktop_core)
    set_target_properties(dak_input_manager_tests PROPERTIES
        C_STANDARD C11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_input_manager_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_input_manager_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_input_manager_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_input_manager_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-input-manager COMMAND dak_input_manager_tests)

    add_executable(dak_font_engine_tests tests/test_font_engine.c)
    target_link_libraries(dak_font_engine_tests PRIVATE dak_desktop_core)
    set_target_properties(dak_font_engine_tests PROPERTIES
        C_STANDARD C11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_font_engine_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_font_engine_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_font_engine_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_font_engine_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-font-engine COMMAND dak_font_engine_tests)

    add_executable(dak_touchscreen_manager_tests tests/test_touchscreen_manager.c)
    target_link_libraries(dak_touchscreen_manager_tests PRIVATE dak_desktop_core)
    set_target_properties(dak_touchscreen_manager_tests PROPERTIES
        C_STANDARD C11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_touchscreen_manager_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_touchscreen_manager_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_touchscreen_manager_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_touchscreen_manager_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-touchscreen-manager COMMAND dak_touchscreen_manager_tests)
endif()
