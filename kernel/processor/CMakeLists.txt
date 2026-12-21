add_library(dak_kernel_processor_scheduler STATIC
    scheduler.c
    scheduler.h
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
