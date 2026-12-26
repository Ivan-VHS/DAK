# Cross-layer implementation qualification metadata. This library records
# readiness evidence only; the kernel capability ledger still grants authority.
add_library(dak_platform_layer_registry STATIC
    layer_registry.c
    include/dak/platform/layer_registry.h
)
target_include_directories(dak_platform_layer_registry PUBLIC
    ${PROJECT_SOURCE_DIR}/native/platform/include
)
set_target_properties(dak_platform_layer_registry PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_platform_layer_registry PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_platform_layer_registry PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_platform_layer_registry PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_platform_layer_registry PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_platform_layer_registry_tests
        tests/test_layer_registry.c
    )
    target_link_libraries(dak_platform_layer_registry_tests PRIVATE
        dak_platform_layer_registry
    )
    if(MSVC)
        target_compile_options(dak_platform_layer_registry_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_platform_layer_registry_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_platform_layer_registry_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_platform_layer_registry_tests PRIVATE
            -fsanitize=address,undefined
        )
    endif()
    add_test(NAME dak-platform-layer-registry COMMAND dak_platform_layer_registry_tests)
endif()
