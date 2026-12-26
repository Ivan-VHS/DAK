add_library(dak_language_contract STATIC
    language_contract.c
    language_contract.h
)
target_include_directories(dak_language_contract PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
set_target_properties(dak_language_contract PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_language_contract PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_language_contract PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_language_contract_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_duck_language_contract.c
    )
    target_link_libraries(dak_language_contract_tests PRIVATE dak_language_contract)
    set_target_properties(dak_language_contract_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_language_contract_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_language_contract_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME duck-language-contract COMMAND dak_language_contract_tests)

    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME duck-language-matrix-validation
            COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/validate_duck_language_matrix.py
                --check --repo-root ${CMAKE_CURRENT_SOURCE_DIR}/../..
        )
        add_test(NAME duck-language-matrix-self-test
            COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/validate_duck_language_matrix.py
                --self-test
        )
    endif()
endif()
