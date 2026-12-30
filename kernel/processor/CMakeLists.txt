add_library(dak_kernel_processor_scheduler STATIC
    scheduler.c
    scheduler.h
    perf_policy.c
    perf_policy.h
)

target_include_directories(dak_kernel_processor_scheduler
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

set_target_properties(dak_kernel_processor_scheduler PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(dak_kernel_processor_scheduler PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_kernel_processor_scheduler PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(DAK_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_kernel_processor_scheduler PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_kernel_processor_scheduler INTERFACE
            -fsanitize=address,undefined
        )
    else()
        message(FATAL_ERROR "DAK_ENABLE_SANITIZERS requires GCC or Clang")
    endif()
endif()

if(BUILD_TESTING)
    add_executable(dak_kernel_processor_scheduler_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_processor_scheduler.c
    )
    target_link_libraries(dak_kernel_processor_scheduler_tests
        PRIVATE dak_kernel_processor_scheduler
    )
    set_target_properties(dak_kernel_processor_scheduler_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )

    if(MSVC)
        target_compile_options(dak_kernel_processor_scheduler_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_kernel_processor_scheduler_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()

    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_kernel_processor_scheduler_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_kernel_processor_scheduler_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()

    add_test(
        NAME dak-kernel-processor-scheduler
        COMMAND dak_kernel_processor_scheduler_tests
    )
endif()


# The x86-64 context backend is compiled and linked in host CI. This checks
# that C declarations, stack-frame layout and the actual assembly symbol agree.
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" AND
   CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    enable_language(ASM)

    add_library(dak_kernel_x86_64_context STATIC
        ../arch/x86_64/context.c
        ../arch/x86_64/context_switch.S
    )
    target_include_directories(dak_kernel_x86_64_context
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/../arch/x86_64
    )
    target_link_libraries(dak_kernel_x86_64_context
        PUBLIC dak_kernel_processor_scheduler
    )
    set_target_properties(dak_kernel_x86_64_context PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    target_compile_options(dak_kernel_x86_64_context PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )

    if(DAK_ENABLE_SANITIZERS)
        target_compile_options(dak_kernel_x86_64_context PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_kernel_x86_64_context INTERFACE
            -fsanitize=address,undefined
        )
    endif()

    if(BUILD_TESTING)
        add_executable(dak_kernel_x86_64_context_tests
            ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_x86_64_context_frame.c
        )
        target_link_libraries(dak_kernel_x86_64_context_tests
            PRIVATE dak_kernel_x86_64_context
        )
        target_compile_options(dak_kernel_x86_64_context_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
        if(DAK_ENABLE_SANITIZERS)
            target_compile_options(dak_kernel_x86_64_context_tests PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(dak_kernel_x86_64_context_tests PRIVATE
                -fsanitize=address,undefined
            )
        endif()
        add_test(
            NAME dak-kernel-x86-64-context-frame
            COMMAND dak_kernel_x86_64_context_tests
        )
    endif()
endif()
