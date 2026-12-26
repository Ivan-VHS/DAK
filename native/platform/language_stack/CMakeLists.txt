add_library(duck_language_stack STATIC
    language_stack.c
    ${PROJECT_SOURCE_DIR}/include/dak/platform/language_stack.h
)

target_include_directories(duck_language_stack
    PUBLIC ${PROJECT_SOURCE_DIR}/include
)

set_target_properties(duck_language_stack PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(duck_language_stack PRIVATE /W4 /sdl)
else()
    target_compile_options(duck_language_stack PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(duck_language_stack PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(duck_language_stack INTERFACE -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(duck_language_stack_tests tests/test_language_stack.c)
    target_link_libraries(duck_language_stack_tests PRIVATE duck_language_stack)

    if(MSVC)
        target_compile_options(duck_language_stack_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duck_language_stack_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()

    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(duck_language_stack_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(duck_language_stack_tests PRIVATE -fsanitize=address,undefined)
    endif()

    add_test(NAME duck-language-stack-contracts COMMAND duck_language_stack_tests)
endif()
