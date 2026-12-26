add_library(dak_ipc_bus STATIC
    ipc_bus.c
    ${PROJECT_SOURCE_DIR}/include/dak/ipc/ipc_bus.h
)
target_include_directories(dak_ipc_bus PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
set_target_properties(dak_ipc_bus PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_ipc_bus PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_ipc_bus PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_ipc_bus PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_ipc_bus PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_ipc_bus_tests tests/test_ipc_bus.c)
    target_link_libraries(dak_ipc_bus_tests PRIVATE dak_ipc_bus)
    set_target_properties(dak_ipc_bus_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_ipc_bus_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_ipc_bus_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_ipc_bus_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_ipc_bus_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-bounded-ipc COMMAND dak_ipc_bus_tests)
endif()
