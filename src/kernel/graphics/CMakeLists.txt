add_library(dak_mora_native_layout STATIC
    mora_native_layout.c
    mora_native_layout.h
)
target_include_directories(dak_mora_native_layout PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)
set_target_properties(dak_mora_native_layout PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_mora_native_layout PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_mora_native_layout PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        -ffreestanding -fno-builtin
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_mora_native_layout_tests
        tests/test_mora_native_layout.c
    )
    target_link_libraries(dak_mora_native_layout_tests PRIVATE
        dak_mora_native_layout
    )
    set_target_properties(dak_mora_native_layout_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_mora_native_layout_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_mora_native_layout_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-mora-native-fixed-layout
        COMMAND dak_mora_native_layout_tests
    )
endif()
