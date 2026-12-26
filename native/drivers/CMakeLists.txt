add_library(dak_pci_inventory STATIC
    pci_inventory.c
    ${PROJECT_SOURCE_DIR}/include/dak/drivers/pci_inventory.h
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
endif()
