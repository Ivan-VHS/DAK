add_library(dak_resource_pulse STATIC
    resource_pulse.c
    resource_pulse.h
)
target_include_directories(dak_resource_pulse PUBLIC
    ${PROJECT_SOURCE_DIR}/foundation
    ${CMAKE_CURRENT_LIST_DIR}
)
install(FILES resource_pulse.h DESTINATION include/dak/system)

target_link_libraries(dak_resource_pulse PUBLIC
    dak_event_journal
    dak_fault_guard
)
set_target_properties(dak_resource_pulse PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_resource_pulse PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_resource_pulse PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_resource_pulse_tests test_resource_pulse.c)
    target_include_directories(dak_resource_pulse_tests PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
    )
    target_link_libraries(dak_resource_pulse_tests PRIVATE dak_resource_pulse)
    set_target_properties(dak_resource_pulse_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_resource_pulse_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_resource_pulse_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-resource-pulse COMMAND dak_resource_pulse_tests)
endif()
