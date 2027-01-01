add_library(dak_system_pulse STATIC
    system_pulse.c
    json.c
    include/dak/system/pulse.h
    include/dak/system/pulse_json.h
)
target_include_directories(dak_system_pulse PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/foundation
)
target_link_libraries(dak_system_pulse PUBLIC dak_layer_matrix)
set_target_properties(dak_system_pulse PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_system_pulse PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_system_pulse PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

install(FILES include/dak/system/pulse.h DESTINATION include/dak/system)
install(FILES include/dak/system/pulse_history.h DESTINATION include/dak/system)

add_library(dak_system_pulse_history STATIC
    pulse_history.c
    include/dak/system/pulse_history.h
)
target_include_directories(dak_system_pulse_history PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(dak_system_pulse_history PUBLIC dak_system_pulse)
set_target_properties(dak_system_pulse_history PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_system_pulse_history PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_system_pulse_history PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()


if(BUILD_TESTING)
    add_executable(dak_system_pulse_tests tests/test_system_pulse.c)
    target_link_libraries(dak_system_pulse_tests PRIVATE dak_system_pulse)
    set_target_properties(dak_system_pulse_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_system_pulse_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_system_pulse_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-system-pulse-contracts COMMAND dak_system_pulse_tests)

    add_executable(dak_system_pulse_history_tests tests/test_system_pulse_history.c)
    target_link_libraries(dak_system_pulse_history_tests PRIVATE dak_system_pulse_history)
    set_target_properties(dak_system_pulse_history_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_system_pulse_history_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_system_pulse_history_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-system-pulse-history COMMAND dak_system_pulse_history_tests)
endif()

# Stable, bounded JSON wire adapter for the existing System Pulse snapshot.
add_library(dak_system_pulse_json STATIC
    pulse_json.c
    include/dak/system/pulse_json.h
)
target_include_directories(dak_system_pulse_json PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(dak_system_pulse_json PUBLIC dak_system_pulse)
set_target_properties(dak_system_pulse_json PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_system_pulse_json PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_system_pulse_json PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

install(FILES include/dak/system/pulse_json.h DESTINATION include/dak/system)

if(BUILD_TESTING)
    add_executable(dak_system_pulse_json_tests tests/test_system_pulse_json.c)
    target_link_libraries(dak_system_pulse_json_tests PRIVATE dak_system_pulse_json)
    set_target_properties(dak_system_pulse_json_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_system_pulse_json_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_system_pulse_json_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(
        NAME dak-system-pulse-json-contracts
        COMMAND dak_system_pulse_json_tests
    )
endif()
