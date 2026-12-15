add_library(dak_gaming_native STATIC
    src/placement.c
    include/dak/gaming/placement.h
)

target_include_directories(dak_gaming_native
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_target_properties(dak_gaming_native PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(dak_gaming_native PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_gaming_native PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_gaming_native_tests tests/test_placement.c)
    target_link_libraries(dak_gaming_native_tests PRIVATE dak_gaming_native)
    set_target_properties(dak_gaming_native_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )

    if(MSVC)
        target_compile_options(dak_gaming_native_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_gaming_native_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()

    add_test(NAME dak-gaming-native-contracts COMMAND dak_gaming_native_tests)
endif()
