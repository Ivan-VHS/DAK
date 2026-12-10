add_library(serein_core
    src/serein.cpp
)
target_include_directories(serein_core PUBLIC include)
target_compile_features(serein_core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(serein_core PRIVATE /W4 /permissive- /sdl)
else()
    target_compile_options(serein_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_executable(serein src/main.cpp)
target_link_libraries(serein PRIVATE serein_core)


include(CTest)
if(BUILD_TESTING)
    add_executable(serein-tests ../tests/serein_tests.cpp)
    target_link_libraries(serein-tests PRIVATE serein_core)
    add_test(NAME serein-contract-tests COMMAND serein-tests)
    add_test(NAME serein-version-smoke COMMAND serein version)
    add_test(NAME serein-help-smoke COMMAND serein help)
endif()

# Bounded Duck kernel device registry. This target is host-testable and does not
# require Limine, privileged I/O, or a bootable image.
add_library(duckos_device_registry STATIC
    kernel/src/device_registry.c
    kernel/src/device_registry.h
)
target_include_directories(duckos_device_registry PUBLIC kernel/src)
set_target_properties(duckos_device_registry PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(duckos_device_registry PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_device_registry PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(duckos_device_registry_tests kernel/tests/test_device_registry.c)
    target_link_libraries(duckos_device_registry_tests PRIVATE duckos_device_registry)
    add_test(NAME duckos-device-registry-contracts COMMAND duckos_device_registry_tests)
endif()
