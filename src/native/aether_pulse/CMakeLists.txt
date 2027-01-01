if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.21)
    project(DakAetherPulse VERSION 1.0.0 LANGUAGES C)
    include(CTest)
endif()

add_library(dak_aether_pulse STATIC
    aether_pulse.c
    include/dak/aether_pulse.h
)
target_include_directories(dak_aether_pulse PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(dak_aether_pulse PUBLIC c_std_11)
set_target_properties(dak_aether_pulse PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(dak_aether_pulse PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_aether_pulse PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_aether_pulse PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_aether_pulse PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_aether_pulse_tests tests/test_aether_pulse.c)
    target_link_libraries(dak_aether_pulse_tests PRIVATE dak_aether_pulse)
    target_compile_features(dak_aether_pulse_tests PRIVATE c_std_11)
    set_target_properties(dak_aether_pulse_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )

    if(MSVC)
        target_compile_options(dak_aether_pulse_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_aether_pulse_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()

    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_aether_pulse_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_aether_pulse_tests PRIVATE -fsanitize=address,undefined)
    endif()

    add_test(NAME dak-aether-pulse-contracts COMMAND dak_aether_pulse_tests)
endif()
