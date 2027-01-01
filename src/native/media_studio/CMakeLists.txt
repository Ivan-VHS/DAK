add_library(dak_media_studio_core STATIC
    media_studio.c
    ${PROJECT_SOURCE_DIR}/include/dak/media_studio.h
)
target_include_directories(dak_media_studio_core PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
set_target_properties(dak_media_studio_core PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(dak_media_studio_core PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_media_studio_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_media_studio_core PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_media_studio_core PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_media_studio_core_tests tests/test_media_studio.c)
    target_link_libraries(dak_media_studio_core_tests PRIVATE dak_media_studio_core)
    set_target_properties(dak_media_studio_core_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_media_studio_core_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_media_studio_core_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_media_studio_core_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_media_studio_core_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-native-media-studio-contracts COMMAND dak_media_studio_core_tests)
endif()
