add_library(dak_io_controller_runtime STATIC
    ../kernel/src/duck_xhci.c
    ../kernel/src/duck_nvme.c
    ../kernel/include/duck_xhci.h
    ../kernel/include/duck_nvme.h
)
target_include_directories(dak_io_controller_runtime PUBLIC
    \${CMAKE_CURRENT_SOURCE_DIR}/../kernel/include
)
set_target_properties(dak_io_controller_runtime PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_io_controller_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_io_controller_runtime PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_io_controller_runtime_tests
        \${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_duck_io_runtime.c
    )
    target_link_libraries(dak_io_controller_runtime_tests PRIVATE dak_io_controller_runtime)
    set_target_properties(dak_io_controller_runtime_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_io_controller_runtime_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_io_controller_runtime_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-io-controller-runtime COMMAND dak_io_controller_runtime_tests)
endif()
