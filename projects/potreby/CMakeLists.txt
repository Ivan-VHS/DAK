add_library(potreby_combat STATIC
    src/combat.c
    include/potreby/combat.h
)
target_include_directories(potreby_combat
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(potreby_combat PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(potreby_combat PRIVATE /W4 /WX /sdl)
else()
    target_compile_options(potreby_combat PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()

if(BUILD_TESTING)
    add_executable(potreby_combat_tests tests/test_combat.c)
    target_link_libraries(potreby_combat_tests PRIVATE potreby_combat)
    set_target_properties(potreby_combat_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(potreby_combat_tests PRIVATE /W4 /WX /sdl)
    else()
        target_compile_options(potreby_combat_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME potreby-combat-determinism COMMAND potreby_combat_tests)
endif()
