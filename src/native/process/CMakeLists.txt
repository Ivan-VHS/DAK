add_library(dak_elf64_loader STATIC
    elf64_loader.c
    user_stack.c
    ${PROJECT_SOURCE_DIR}/include/dak/process/elf64_loader.h
    ${PROJECT_SOURCE_DIR}/include/dak/process/user_stack.h
)
target_include_directories(dak_elf64_loader PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
set_target_properties(dak_elf64_loader PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_elf64_loader PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_elf64_loader PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_elf64_loader PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_elf64_loader PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_elf64_loader_tests tests/test_elf64_loader.c)
    target_link_libraries(dak_elf64_loader_tests PRIVATE dak_elf64_loader)
    set_target_properties(dak_elf64_loader_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_elf64_loader_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_elf64_loader_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_elf64_loader_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_elf64_loader_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-elf64-loader COMMAND dak_elf64_loader_tests)
endif()

if(BUILD_TESTING)
    add_executable(dak_user_stack_tests tests/test_user_stack.c)
    target_link_libraries(dak_user_stack_tests PRIVATE dak_elf64_loader)
    set_target_properties(dak_user_stack_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_user_stack_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_user_stack_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_user_stack_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_user_stack_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-user-stack COMMAND dak_user_stack_tests)
endif()
