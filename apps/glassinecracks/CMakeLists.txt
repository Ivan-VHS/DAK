cmake_minimum_required(VERSION 3.21)

project(Glassinecracks VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Multimedia)

add_executable(Glassinecracks
    src/main.cpp
    src/alarm_clock_window.cpp
    src/alarm_clock_window.hpp
    src/alarm_scheduler.cpp
    src/alarm_scheduler.hpp
)

target_link_libraries(Glassinecracks PRIVATE
    Qt6::Widgets
    Qt6::Multimedia
)

if(WIN32)
    set_target_properties(Glassinecracks PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

if(MSVC)
    target_compile_options(Glassinecracks PRIVATE /W4 /permissive- /sdl)
else()
    target_compile_options(Glassinecracks PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

include(CTest)

if(BUILD_TESTING)
    add_executable(glassinecracks_alarm_tests
        tests/alarm_scheduler_tests.cpp
        src/alarm_scheduler.cpp
    )
    target_link_libraries(glassinecracks_alarm_tests PRIVATE Qt6::Core)
    add_test(NAME glassinecracks_alarm_tests COMMAND glassinecracks_alarm_tests)
endif()
