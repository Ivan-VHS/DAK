add_library(dak_mora_pulse STATIC
    \${PROJECT_SOURCE_DIR}/src/system/pulse.c
    \${PROJECT_SOURCE_DIR}/include/dak/system/pulse.h
)

target_include_directories(dak_mora_pulse
    PUBLIC \${PROJECT_SOURCE_DIR}/include
)

set_target_properties(dak_mora_pulse PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(dak_mora_pulse PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_mora_pulse PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_mora_pulse PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_mora_pulse INTERFACE -fsanitize=address,undefined)
endif()

add_library(dak_mora_pulse_history STATIC
    \${PROJECT_SOURCE_DIR}/src/system/pulse_history.c
    \${PROJECT_SOURCE_DIR}/include/dak/system/pulse_history.h
)

target_include_directories(dak_mora_pulse_history
    PUBLIC \${PROJECT_SOURCE_DIR}/include
)
target_link_libraries(dak_mora_pulse_history PUBLIC dak_mora_pulse)

set_target_properties(dak_mora_pulse_history PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(dak_mora_pulse_history PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_mora_pulse_history PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_mora_pulse_history PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_mora_pulse_history INTERFACE -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_mora_pulse_tests tests/test_pulse.c)
    target_link_libraries(dak_mora_pulse_tests PRIVATE dak_mora_pulse)
    set_target_properties(dak_mora_pulse_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )

    if(MSVC)
        target_compile_options(dak_mora_pulse_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mora_pulse_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()

    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_mora_pulse_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_mora_pulse_tests PRIVATE -fsanitize=address,undefined)
    endif()

    add_test(NAME dak-mora-pulse-contracts COMMAND dak_mora_pulse_tests)

    add_executable(dak_mora_pulse_history_tests tests/test_pulse_history.c)
    target_link_libraries(dak_mora_pulse_history_tests PRIVATE dak_mora_pulse_history)
    set_target_properties(dak_mora_pulse_history_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )

    if(MSVC)
        target_compile_options(dak_mora_pulse_history_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mora_pulse_history_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()

    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_mora_pulse_history_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_mora_pulse_history_tests PRIVATE -fsanitize=address,undefined)
    endif()

    add_test(NAME dak-mora-pulse-history COMMAND dak_mora_pulse_history_tests)
endif()
