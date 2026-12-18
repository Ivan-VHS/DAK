add_library(dak_potreby_combat STATIC
    src/combat.c
    include/potreby/combat.h
)
target_include_directories(dak_potreby_combat PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/include
)
target_link_libraries(dak_potreby_combat PUBLIC dak_game_engine)
set_target_properties(dak_potreby_combat PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_potreby_combat PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_potreby_combat PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_potreby_combat PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(dak_potreby_combat INTERFACE -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_potreby_combat_tests tests/test_combat.c)
    target_link_libraries(dak_potreby_combat_tests PRIVATE dak_potreby_combat)
    set_target_properties(dak_potreby_combat_tests PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_potreby_combat_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_potreby_combat_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_potreby_combat_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(dak_potreby_combat_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-potreby-combat COMMAND dak_potreby_combat_tests)
endif()
