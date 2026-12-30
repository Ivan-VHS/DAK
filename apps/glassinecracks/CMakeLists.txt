cmake_minimum_required(VERSION 3.21)

project(Glassinecracks VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets WebEngineWidgets)

add_executable(Glassinecracks
    src/main.cpp
    src/browser_window.cpp
    src/browser_window.hpp
    src/address_resolver.cpp
    src/address_resolver.hpp
)

target_link_libraries(Glassinecracks PRIVATE
    Qt6::Widgets
    Qt6::WebEngineWidgets
)

if(MSVC)
    target_compile_options(Glassinecracks PRIVATE /W4 /permissive- /sdl)
else()
    target_compile_options(Glassinecracks PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

include(CTest)

if(BUILD_TESTING)
    add_executable(glassinecracks_address_tests
        tests/address_resolver_tests.cpp
        src/address_resolver.cpp
    )
    target_link_libraries(glassinecracks_address_tests PRIVATE Qt6::Core)
    add_test(NAME glassinecracks_address_tests COMMAND glassinecracks_address_tests)
endif()
