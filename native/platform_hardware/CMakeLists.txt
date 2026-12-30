add_library(dak_platform_hardware STATIC
    ../kernel/src/duck_cpu_x86_64.c
    ../kernel/src/duck_pci.c
    ../kernel/src/duck_pci_ecam.c
    ../kernel/src/duck_acpi.c
    ../kernel/src/duck_pci_resources.c
    ../kernel/src/duck_dma.c
    ../kernel/include/duck_cpu.h
    ../kernel/include/duck_pci.h
    ../kernel/include/duck_pci_ecam.h
    ../kernel/include/duck_acpi.h
    ../kernel/include/duck_pci_resources.h
    ../kernel/include/duck_dma.h
)
target_include_directories(dak_platform_hardware PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../kernel/include
)
set_target_properties(dak_platform_hardware PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_platform_hardware PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_platform_hardware PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_platform_hardware_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_duck_platform_hardware.c
    )
    add_executable(dak_platform_services_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_duck_platform_services.c
    )
    foreach(test_target dak_platform_hardware_tests dak_platform_services_tests)
        target_link_libraries(${test_target} PRIVATE dak_platform_hardware)
        set_target_properties(${test_target} PROPERTIES
            C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options(${test_target} PRIVATE /W4 /sdl)
        else()
            target_compile_options(${test_target} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
            )
        endif()
    endforeach()
    add_test(NAME dak-platform-hardware COMMAND dak_platform_hardware_tests)
    add_test(NAME dak-platform-services COMMAND dak_platform_services_tests)
endif()
