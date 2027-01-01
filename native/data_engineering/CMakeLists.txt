add_library(dak_data_engineering STATIC
    src/columnar.c
    include/dak/data/columnar.h
)
target_include_directories(dak_data_engineering PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(dak_data_engineering PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_data_engineering PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_data_engineering PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_data_engineering_tests tests/test_columnar.c)
    target_link_libraries(dak_data_engineering_tests PRIVATE dak_data_engineering)
    set_target_properties(dak_data_engineering_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_data_engineering_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_data_engineering_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-data-engineering-columnar-contracts
        COMMAND dak_data_engineering_tests
    )
endif()

install(TARGETS dak_data_engineering ARCHIVE DESTINATION lib)
install(DIRECTORY include/dak/data DESTINATION include/dak)
