cmake_minimum_required(VERSION 3.16)
project(OPlagueDeviceInventory LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(oplage_device_inventory STATIC
    src/device_inventory.c
    src/authenticode.c
    include/oplage/device_inventory.h
    include/oplage/authenticode.h
)
target_include_directories(oplage_device_inventory PUBLIC include)
if(MSVC)
    target_compile_options(oplage_device_inventory PRIVATE /W4 /sdl /utf-8)
else()
    target_compile_options(oplage_device_inventory PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(WIN32)
    target_link_libraries(oplage_device_inventory PUBLIC setupapi cfgmgr32 wintrust)
    add_executable(oplage_devices src/main.c)
    target_link_libraries(oplage_devices PRIVATE oplage_device_inventory)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(oplage_device_inventory_tests tests/test_inventory.c)
    target_link_libraries(oplage_device_inventory_tests PRIVATE oplage_device_inventory)
    add_test(NAME oplage_device_inventory COMMAND oplage_device_inventory_tests)
endif()
