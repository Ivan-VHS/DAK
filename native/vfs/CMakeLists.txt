add_library(dak_vfs STATIC
    ../kernel/src/duck_vfs.c
    ../kernel/include/duck_vfs.h
)
target_include_directories(dak_vfs PUBLIC
    \${CMAKE_CURRENT_SOURCE_DIR}/../kernel/include
)
set_target_properties(dak_vfs PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_vfs PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_vfs PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_vfs_tests \${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_duck_vfs.c)
    target_link_libraries(dak_vfs_tests PRIVATE dak_vfs)
    set_target_properties(dak_vfs_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_vfs_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_vfs_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-vfs-contracts COMMAND dak_vfs_tests)
endif()
