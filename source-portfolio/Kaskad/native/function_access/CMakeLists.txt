cmake_minimum_required(VERSION 3.16)
project(IVHFunctionAccess LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Keep research_search as the sole owner of its implementation. A focused
# configure of this directory imports the canonical target instead of
# compiling a second copy of research_search.c into function access.
if(NOT TARGET kaskad_research_search)
    add_subdirectory(
        "${CMAKE_CURRENT_LIST_DIR}/../research_search"
        "${CMAKE_CURRENT_BINARY_DIR}/research-search"
    )
endif()

add_library(ivh_function_access STATIC
    src/registry.c
    src/project_catalog.c
    src/project_actions.c
)
target_include_directories(ivh_function_access PUBLIC include)
target_link_libraries(ivh_function_access PUBLIC kaskad_research_search)
if(MSVC)
    target_compile_options(ivh_function_access PRIVATE /W4 /sdl /utf-8)
else()
    target_compile_options(ivh_function_access PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_executable(function_access src/main.c)
target_link_libraries(function_access PRIVATE ivh_function_access)
if(WIN32)
    add_executable(function_access_gui WIN32 src/win32_main.c)
    target_link_libraries(function_access_gui PRIVATE ivh_function_access user32 gdi32)
    if(MSVC)
        target_compile_options(function_access_gui PRIVATE /W4 /sdl /utf-8)
    else()
        target_compile_options(function_access_gui PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(function_access_tests tests/test_registry.c)
    target_link_libraries(function_access_tests PRIVATE ivh_function_access)
    add_test(NAME function_access_registry COMMAND function_access_tests)
endif()
