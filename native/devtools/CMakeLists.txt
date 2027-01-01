# DAK-owned diagnostics reuse the bounded boot trace ring. The compiler remains Reaper-owned.
add_library(dak_native_devtools_trace STATIC
    ${PROJECT_SOURCE_DIR}/native/kernel/src/boot_trace.c
    ${PROJECT_SOURCE_DIR}/native/kernel/src/boot_trace.h
)
target_include_directories(dak_native_devtools_trace PUBLIC
    ${PROJECT_SOURCE_DIR}/native/kernel/src
)
set_target_properties(dak_native_devtools_trace PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_native_devtools_trace PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_native_devtools_trace PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_native_devtools_trace_tests
        ${PROJECT_SOURCE_DIR}/native/kernel/tests/test_boot_trace.c
    )
    target_link_libraries(dak_native_devtools_trace_tests PRIVATE dak_native_devtools_trace)
    if(MSVC)
        target_compile_options(dak_native_devtools_trace_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_native_devtools_trace_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-native-devtools-trace COMMAND dak_native_devtools_trace_tests)
endif()

install(TARGETS dak_native_devtools_trace ARCHIVE DESTINATION lib)
install(FILES ${PROJECT_SOURCE_DIR}/native/kernel/src/boot_trace.h
    DESTINATION include/dak/devtools
)
