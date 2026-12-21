add_library(potreby_round_rng STATIC
    native/round_rng.c
    include/potreby/round_rng.h
)

target_include_directories(potreby_round_rng PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(potreby_round_rng PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(potreby_round_rng PRIVATE /W4 /sdl)
else()
    target_compile_options(potreby_round_rng PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(potreby_round_rng PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(potreby_round_rng INTERFACE
        -fsanitize=address,undefined
    )
endif()

if(BUILD_TESTING)
    add_executable(potreby_round_rng_tests
        tests/test_round_rng.c
    )
    target_link_libraries(potreby_round_rng_tests PRIVATE potreby_round_rng)
    set_target_properties(potreby_round_rng_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )

    if(MSVC)
        target_compile_options(potreby_round_rng_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(potreby_round_rng_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()

    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby_round_rng_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(potreby_round_rng_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()

    add_test(NAME potreby-round-rng-contracts
        COMMAND potreby_round_rng_tests
    )
endif()
