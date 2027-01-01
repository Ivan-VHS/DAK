add_library(dak_kernel_runtime STATIC
    ../kernel/src/duck_scheduler.c
    ../kernel/src/duck_syscall.c
    ../kernel/src/duck_apic.c
    ../kernel/include/duck_scheduler.h
    ../kernel/include/duck_syscall.h
    ../kernel/include/duck_apic.h
)
target_include_directories(dak_kernel_runtime PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../kernel/include
)
set_target_properties(dak_kernel_runtime PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_kernel_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_runtime PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_kernel_runtime_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_duck_kernel_runtime.c
    )
    target_link_libraries(dak_kernel_runtime_tests PRIVATE dak_kernel_runtime)
    set_target_properties(dak_kernel_runtime_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_kernel_runtime_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_runtime_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-kernel-runtime COMMAND dak_kernel_runtime_tests)
endif()

include(CheckLanguage)
check_language(ASM)
if(CMAKE_ASM_COMPILER)
    enable_language(ASM)
    if(CMAKE_ASM_COMPILER_ID MATCHES "GNU|Clang")
        add_library(dak_x86_64_context_switch STATIC
            ../kernel/arch/x86_64/context_switch.S
            ../kernel/arch/x86_64/syscall_entry.S
        )
    endif()
endif()
