cmake_minimum_required(VERSION 3.20)
project(NoiCineCore VERSION 1.5.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(noi_cinecore STATIC src/studio_core.cpp)
target_include_directories(noi_cinecore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(noi_cinecore PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(noi_cinecore PRIVATE /W4 /permissive-)
else()
    target_compile_options(noi_cinecore PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(noi_native_smoke src/smoke.cpp)
target_link_libraries(noi_native_smoke PRIVATE noi_cinecore)

enable_testing()
add_test(NAME noi_native_core_smoke COMMAND noi_native_smoke)

option(NOI_WITH_QT6_WIDGETS "Build the optional Qt6 Widgets host shell (not required by the core)" OFF)
if(NOI_WITH_QT6_WIDGETS)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
    message(STATUS "Qt6 Widgets found. The application front-end remains the Python/Tk host until a native FFplay surface adapter is enabled.")
endif()
