add_library(dak_vm STATIC
    dak_vm.c
    dak_vm.h
    dak_vm_x86_64_adapter.c
    dak_vm_x86_64_adapter.h
)
target_include_directories(dak_vm PUBLIC
    \${PROJECT_SOURCE_DIR}/kernel/vm
    \${PROJECT_SOURCE_DIR}/foundation
    \${PROJECT_SOURCE_DIR}/kernel/arch/x86_64
)
target_link_libraries(dak_vm PUBLIC dak_frame_allocator)
set_target_properties(dak_vm PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_vm PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_vm PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_vm PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_vm PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_vm_tests tests/test_dak_vm.c)
    target_link_libraries(dak_vm_tests PRIVATE dak_vm)
    set_target_properties(dak_vm_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_vm_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_vm_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_vm_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_vm_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-vm-demand-cow-oom COMMAND dak_vm_tests)
endif()
