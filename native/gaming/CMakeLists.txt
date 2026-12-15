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

if(DAK_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_gaming_native PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_gaming_native INTERFACE
            -fsanitize=address,undefined
        )
    else()
        message(FATAL_ERROR "DAK_ENABLE_SANITIZERS requires GCC or Clang")
    endif()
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

    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_gaming_native_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_gaming_native_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()

    add_test(NAME dak-gaming-native-contracts COMMAND dak_gaming_native_tests)
endif()
