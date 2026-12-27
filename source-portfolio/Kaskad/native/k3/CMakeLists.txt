cmake_minimum_required(VERSION 3.16)

project(KaskadK3Native VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(CTest)

add_library(kaskad_k3_native STATIC
    src/k3.c
    include/kaskad/k3.h
)
target_include_directories(kaskad_k3_native PUBLIC
    \${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(kaskad_k3_native PRIVATE /W4 /WX /sdl)
else()
    target_compile_options(kaskad_k3_native PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(kaskad-k3-native-bench tests/bench_k3.c)
    target_link_libraries(kaskad-k3-native-bench PRIVATE kaskad_k3_native)
    if(MSVC)
        target_compile_options(kaskad-k3-native-bench PRIVATE /W4 /WX /sdl)
    else()
        target_compile_options(kaskad-k3-native-bench PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()

    add_executable(kaskad-k3-native-tests tests/test_k3.c)
    target_link_libraries(kaskad-k3-native-tests PRIVATE kaskad_k3_native)
    if(MSVC)
        target_compile_options(kaskad-k3-native-tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(kaskad-k3-native-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME kaskad-native-k3-v1 COMMAND kaskad-k3-native-tests)
endif()
