# Bounded, side-effect-free foreign-source intake for Duck user space.
# This library is not linked into the freestanding kernel.
add_library(dak_polyglot_intake STATIC
    intake.c
    ../../include/dak/polyglot/intake.h
)
target_include_directories(dak_polyglot_intake PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)
set_target_properties(dak_polyglot_intake PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_polyglot_intake PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_polyglot_intake PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_polyglot_intake PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_polyglot_intake INTERFACE -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_polyglot_intake_tests
        ../../tests/test_polyglot_intake.c
    )
    target_link_libraries(dak_polyglot_intake_tests PRIVATE dak_polyglot_intake)
    set_target_properties(dak_polyglot_intake_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_polyglot_intake_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_polyglot_intake_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_polyglot_intake_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_polyglot_intake_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-polyglot-intake-contracts COMMAND dak_polyglot_intake_tests)
endif()


# Evidence-gated language admission is host-side policy; it does not execute code.
add_library(dak_polyglot_admission STATIC
    admission.c
    ../../include/dak/polyglot/admission.h
)
target_include_directories(dak_polyglot_admission PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)
set_target_properties(dak_polyglot_admission PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_polyglot_admission PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_polyglot_admission PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_polyglot_admission PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_polyglot_admission INTERFACE -fsanitize=address,undefined)
endif()
if(BUILD_TESTING)
    add_executable(dak_polyglot_admission_tests ../../tests/test_polyglot_admission.c)
    target_link_libraries(dak_polyglot_admission_tests PRIVATE dak_polyglot_admission)
    set_target_properties(dak_polyglot_admission_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_polyglot_admission_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_polyglot_admission_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_polyglot_admission_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_polyglot_admission_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-polyglot-admission-contracts COMMAND dak_polyglot_admission_tests)
endif()
