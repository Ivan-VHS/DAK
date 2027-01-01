cmake_minimum_required(VERSION 3.21)
project(PotrebyDakSessionContract LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(CTest)

add_library(dak_potreby_session STATIC
    ../src/dak_session.c
    ../include/potreby/dak_session.h
)
target_include_directories(dak_potreby_session PUBLIC ../include)

if(MSVC)
    target_compile_options(dak_potreby_session PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_potreby_session PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_potreby_session_tests ../tests/test_dak_session.c)
    target_link_libraries(dak_potreby_session_tests PRIVATE dak_potreby_session)
    if(MSVC)
        target_compile_options(dak_potreby_session_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(dak_potreby_session_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -UNDEBUG
        )
    endif()
    add_test(NAME dak-potreby-dak-session COMMAND dak_potreby_session_tests)
endif()

install(TARGETS dak_potreby_session ARCHIVE DESTINATION lib)
install(FILES ../schemas/dak-session.v1.schema.json DESTINATION share/potreby/schemas)
