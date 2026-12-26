add_library(dak_ai_cpu_runtime STATIC
    ai_runtime.c
    \${PROJECT_SOURCE_DIR}/include/dak/ai/runtime.h
)
target_include_directories(dak_ai_cpu_runtime PUBLIC \${PROJECT_SOURCE_DIR}/include)
set_target_properties(dak_ai_cpu_runtime PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_ai_cpu_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_ai_cpu_runtime PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(UNIX)
    target_link_libraries(dak_ai_cpu_runtime PUBLIC m)
endif()

if(BUILD_TESTING)
    add_executable(dak_ai_cpu_runtime_tests \${PROJECT_SOURCE_DIR}/tests/test_duck_ai_runtime.c)
    target_link_libraries(dak_ai_cpu_runtime_tests PRIVATE dak_ai_cpu_runtime)
    if(MSVC)
        target_compile_options(dak_ai_cpu_runtime_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_ai_cpu_runtime_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-ai-cpu-runtime COMMAND dak_ai_cpu_runtime_tests)
endif()
