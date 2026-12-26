# Kernel-side GPU resource contract. This target contains no hosted graphics API
# and no physical driver: real MMIO/DMA remains behind trusted native backends.
add_library(dak_kernel_gpu_core STATIC
    gpu_core.c
    gpu_core.h
)
target_include_directories(dak_kernel_gpu_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
set_target_properties(dak_kernel_gpu_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_kernel_gpu_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_gpu_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_kernel_gpu_core PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_kernel_gpu_core PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_kernel_gpu_core_tests
        ../../tests/test_kernel_gpu_core.c
    )
    target_link_libraries(dak_kernel_gpu_core_tests PRIVATE dak_kernel_gpu_core)
    set_target_properties(dak_kernel_gpu_core_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_kernel_gpu_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_gpu_core_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_kernel_gpu_core_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_kernel_gpu_core_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-kernel-gpu-core-lifecycle
        COMMAND dak_kernel_gpu_core_tests
    )
endif()
