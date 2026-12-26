add_library(dak_pci_inventory STATIC
    pci_inventory.c
    acpi_madt.c
    ${PROJECT_SOURCE_DIR}/include/dak/drivers/pci_inventory.h
    ${PROJECT_SOURCE_DIR}/include/dak/platform/acpi_madt.h
)
target_include_directories(dak_pci_inventory PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)
set_target_properties(dak_pci_inventory PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_pci_inventory PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_pci_inventory PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_pci_inventory PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_pci_inventory PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_pci_inventory_tests tests/test_pci_inventory.c)
    target_link_libraries(dak_pci_inventory_tests PRIVATE dak_pci_inventory)
    set_target_properties(dak_pci_inventory_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_pci_inventory_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_pci_inventory_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_pci_inventory_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_pci_inventory_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-pci-inventory COMMAND dak_pci_inventory_tests)

    add_executable(dak_acpi_madt_tests tests/test_acpi_madt.c)
    target_link_libraries(dak_acpi_madt_tests PRIVATE dak_pci_inventory)
    set_target_properties(dak_acpi_madt_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_acpi_madt_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_acpi_madt_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_acpi_madt_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_acpi_madt_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-acpi-madt COMMAND dak_acpi_madt_tests)
endif()
