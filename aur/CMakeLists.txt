add_library(dak_aur_update STATIC
    src/update.c
    include/dak/aur/update.h
)
target_include_directories(dak_aur_update PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_aur_update PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_aur_update PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_aur_update PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(dak_aur_update_tests tests/test_update.c)
    target_link_libraries(dak_aur_update_tests PRIVATE dak_aur_update)
    set_target_properties(dak_aur_update_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_aur_update_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_aur_update_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME dak-aur-update-contracts COMMAND dak_aur_update_tests)
endif()
