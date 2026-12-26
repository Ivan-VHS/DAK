add_library(dak_service_yard STATIC
    src/duck_service_yard.c
    include/duck_service_yard.h
)
target_include_directories(dak_service_yard PUBLIC
    \${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(dak_service_yard PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_service_yard PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_service_yard PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_service_yard_tests
        \${PROJECT_SOURCE_DIR}/tests/test_duck_service_yard.c
    )
    target_link_libraries(dak_service_yard_tests PRIVATE dak_service_yard)
    if(MSVC)
        target_compile_options(dak_service_yard_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_service_yard_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-service-yard COMMAND dak_service_yard_tests)
endif()
