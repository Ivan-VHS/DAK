add_library(dak_component_runtime STATIC
    src/duck_component_runtime.c
    include/duck_component_runtime.h
)
target_include_directories(dak_component_runtime PUBLIC \${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(dak_component_runtime PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_component_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_component_runtime PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

include(CheckLanguage)
check_language(CXX)
if(CMAKE_CXX_COMPILER)
    enable_language(CXX)
    add_library(dak_component_cpp_host STATIC cpp/component_host.cpp)
    target_include_directories(dak_component_cpp_host PUBLIC
        \${CMAKE_CURRENT_SOURCE_DIR}/cpp
        \${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(dak_component_cpp_host PUBLIC dak_component_runtime)
    set_target_properties(dak_component_cpp_host PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_component_cpp_host PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_component_cpp_host PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
endif()

find_program(DUCK_CARGO_EXECUTABLE cargo)
if(DUCK_CARGO_EXECUTABLE)
    add_custom_target(dak_rust_component_runtime
        COMMAND \${DUCK_CARGO_EXECUTABLE} build --manifest-path
            \${CMAKE_CURRENT_SOURCE_DIR}/rust/Cargo.toml --release
        WORKING_DIRECTORY \${CMAKE_CURRENT_SOURCE_DIR}/rust
        COMMENT "Building the no_std Rust component ABI validator"
        VERBATIM
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_component_runtime_tests \${PROJECT_SOURCE_DIR}/tests/test_duck_component_runtime.c)
    target_link_libraries(dak_component_runtime_tests PRIVATE dak_component_runtime)
    if(MSVC)
        target_compile_options(dak_component_runtime_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_component_runtime_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-component-runtime COMMAND dak_component_runtime_tests)
endif()
