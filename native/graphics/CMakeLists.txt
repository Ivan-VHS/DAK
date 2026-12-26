# Host-testable GPU HAL/RHI and staged fault-recovery policy.
# Hardware access remains behind qualified driver callbacks.
add_library(dak_gpu_runtime STATIC
    gpu_runtime.c
    \${PROJECT_SOURCE_DIR}/include/dak/graphics/gpu_runtime.h
)
target_include_directories(dak_gpu_runtime PUBLIC \${PROJECT_SOURCE_DIR}/include)
set_target_properties(dak_gpu_runtime PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

add_library(dak_gpu_fault_guard STATIC
    gpu_fault_guard.c
    \${PROJECT_SOURCE_DIR}/include/dak/graphics/gpu_fault_guard.h
)
target_include_directories(dak_gpu_fault_guard PUBLIC \${PROJECT_SOURCE_DIR}/include)
target_link_libraries(dak_gpu_fault_guard PUBLIC dak_gpu_runtime)
set_target_properties(dak_gpu_fault_guard PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

foreach(target dak_gpu_runtime dak_gpu_fault_guard)
    if(MSVC)
        target_compile_options(\${target} PRIVATE /W4 /sdl)
    else()
        target_compile_options(\${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(\${target} PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(\${target} PUBLIC -fsanitize=address,undefined)
    endif()
endforeach()

if(BUILD_TESTING)
    add_executable(dak_gpu_runtime_tests tests/test_gpu_runtime.c)
    target_link_libraries(dak_gpu_runtime_tests PRIVATE dak_gpu_runtime)
    add_test(NAME dak-gpu-runtime-contracts COMMAND dak_gpu_runtime_tests)

    add_executable(dak_gpu_fault_guard_tests tests/test_gpu_fault_guard.c)
    target_link_libraries(dak_gpu_fault_guard_tests PRIVATE dak_gpu_fault_guard)
    add_test(NAME dak-gpu-fault-guard-recovery COMMAND dak_gpu_fault_guard_tests)

    foreach(target dak_gpu_runtime_tests dak_gpu_fault_guard_tests)
        if(MSVC)
            target_compile_options(\${target} PRIVATE /W4 /sdl)
        else()
            target_compile_options(\${target} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
            )
        endif()
        if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(\${target} PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(\${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endforeach()
endif()
