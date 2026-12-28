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

# Signed .udrv package transaction manager. Crypto and storage backends
# are injected; installation is tested with deterministic host callbacks.
add_library(dak_signed_driver_package STATIC
    ${PROJECT_SOURCE_DIR}/kernel/drivers/driver_package.c
    ${PROJECT_SOURCE_DIR}/kernel/drivers/driver_package.h
)
target_include_directories(dak_signed_driver_package PUBLIC
    ${PROJECT_SOURCE_DIR}/kernel/drivers
)
set_target_properties(dak_signed_driver_package PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_signed_driver_package PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_signed_driver_package PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()
if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dak_signed_driver_package PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(dak_signed_driver_package PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(dak_signed_driver_package_tests
        ${PROJECT_SOURCE_DIR}/tests/test_driver_package.c
    )
    target_link_libraries(dak_signed_driver_package_tests PRIVATE dak_signed_driver_package)
    set_target_properties(dak_signed_driver_package_tests PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_signed_driver_package_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_signed_driver_package_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    if(DAK_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dak_signed_driver_package_tests PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(dak_signed_driver_package_tests PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME dak-signed-driver-package COMMAND dak_signed_driver_package_tests)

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
