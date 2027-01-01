cmake_minimum_required(VERSION 3.16)
project(KaskadResearchWorkbench LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(kaskad_workbench_catalog STATIC src/catalog.c)
target_include_directories(kaskad_workbench_catalog PUBLIC include)
if(MSVC)
    target_compile_options(kaskad_workbench_catalog PRIVATE /W4 /sdl /utf-8)
else()
    target_compile_options(kaskad_workbench_catalog PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(WIN32)
    add_executable(kaskad_research_workbench WIN32 src/win32_main.c)
    target_link_libraries(kaskad_research_workbench PRIVATE
        kaskad_workbench_catalog ivh_function_access
        user32 gdi32 comdlg32)
    target_compile_definitions(kaskad_research_workbench PRIVATE
        UNICODE _UNICODE WINVER=0x0603 _WIN32_WINNT=0x0603)
    if(MSVC)
        target_compile_options(kaskad_research_workbench PRIVATE /W4 /sdl /utf-8)
    else()
        target_compile_options(kaskad_research_workbench PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
else()
    message(STATUS "Kaskad Research Workbench GUI is a native Win32 target; catalog tests remain portable.")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(kaskad_workbench_catalog_tests tests/test_catalog.c)
    target_link_libraries(kaskad_workbench_catalog_tests PRIVATE kaskad_workbench_catalog)
    add_test(NAME kaskad_workbench_catalog COMMAND kaskad_workbench_catalog_tests)
endif()
