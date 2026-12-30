add_library(dak_desktop_core STATIC desktop_core.c)
target_include_directories(dak_desktop_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
set_target_properties(dak_desktop_core PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_desktop_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_desktop_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(UNIX)
    target_link_libraries(dak_desktop_core PUBLIC m)
endif()

if(BUILD_TESTING)
    add_executable(dak_native_desktop_core_tests tests/test_desktop_core.c)
    target_link_libraries(dak_native_desktop_core_tests PRIVATE dak_desktop_core)
    if(MSVC)
        target_compile_options(dak_native_desktop_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_native_desktop_core_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-native-desktop-core COMMAND dak_native_desktop_core_tests)
endif()

install(TARGETS dak_desktop_core ARCHIVE DESTINATION lib)
install(FILES ${PROJECT_SOURCE_DIR}/include/dak/desktop/desktop_core.h
    DESTINATION include/dak/desktop
)
