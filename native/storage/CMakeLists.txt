add_library(dak_vfs_mem STATIC
    vfs_mem.c
    ${PROJECT_SOURCE_DIR}/include/dak/storage/vfs.h
)
target_include_directories(dak_vfs_mem PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
target_link_libraries(dak_vfs_mem PUBLIC dak_desktop_core)
set_target_properties(dak_vfs_mem PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_vfs_mem PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_vfs_mem PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_vfs_mem PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_vfs_mem PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_vfs_mem_tests tests/test_vfs_mem.c)
    target_link_libraries(dak_vfs_mem_tests PRIVATE dak_vfs_mem)
    set_target_properties(dak_vfs_mem_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_vfs_mem_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_vfs_mem_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_vfs_mem_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_vfs_mem_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-bounded-vfs COMMAND dak_vfs_mem_tests)
endif()
