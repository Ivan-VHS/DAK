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

# Deterministic early-boot trace with bounded memory and no heap dependency.
add_library(duckos_boot_trace STATIC
    kernel/src/boot_trace.c
    kernel/src/boot_trace.h
)
target_include_directories(duckos_boot_trace PUBLIC kernel/src)
set_target_properties(duckos_boot_trace PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(duckos_boot_trace PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_boot_trace PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(duckos_boot_trace_tests kernel/tests/test_boot_trace.c)
    target_link_libraries(duckos_boot_trace_tests PRIVATE duckos_boot_trace)
    add_test(NAME duckos-boot-trace-contracts COMMAND duckos_boot_trace_tests)
endif()


# Native kernel-facing dispatcher for the 563 stable Duck system-program IDs.
add_library(duckos_system_services STATIC
    kernel/src/system_services.c kernel/src/boot_trace.c kernel/src/device_registry.c kernel/src/service_registry.c kernel/src/initramfs.c kernel/net/netstack.c
)
target_include_directories(duckos_system_services PUBLIC kernel/src kernel/net)
set_target_properties(duckos_system_services PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(duckos_system_services PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_system_services PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()
if(BUILD_TESTING)
    add_executable(duckos_system_services_tests kernel/tests/test_system_services.c)
    target_link_libraries(duckos_system_services_tests PRIVATE duckos_system_services)
    if(MSVC)
        target_compile_options(duckos_system_services_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_system_services_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME duckos-native-system-services-563 COMMAND duckos_system_services_tests)
endif()

add_library(duckos_service_registry STATIC
    kernel/src/service_registry.c
)
target_include_directories(duckos_service_registry PUBLIC kernel/src)
set_target_properties(duckos_service_registry PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(duckos_service_registry PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_service_registry PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
endif()
if(BUILD_TESTING)
    add_executable(duckos_service_registry_tests kernel/tests/test_service_registry.c)
    target_link_libraries(duckos_service_registry_tests PRIVATE duckos_service_registry)
    if(MSVC)
        target_compile_options(duckos_service_registry_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_service_registry_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror)
    endif()
    add_test(NAME duckos-service-registry-contracts COMMAND duckos_service_registry_tests)
endif()

add_library(duckos_pci_runtime STATIC
    kernel/src/pci_runtime.c
    kernel/src/xhci.c
    kernel/src/e1000.c
    kernel/src/device_registry.c
    ../kernel/drivers/device.c
    ../kernel/drivers/pci.c
    ../kernel/drivers/hw_resources.c
)
target_include_directories(duckos_pci_runtime PUBLIC
    kernel/src ../kernel/drivers ../foundation
)
set_target_properties(duckos_pci_runtime PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(duckos_pci_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_pci_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_executable(duckos_pci_runtime_tests kernel/tests/test_pci_runtime.c)
target_link_libraries(duckos_pci_runtime_tests PRIVATE duckos_pci_runtime)
set_target_properties(duckos_pci_runtime_tests PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(duckos_pci_runtime_tests PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_pci_runtime_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
add_test(NAME duckos-pci-driver-binding COMMAND duckos_pci_runtime_tests)

add_library(duckos_firmware_runtime STATIC
    kernel/src/firmware_runtime.c
    ../kernel/drivers/acpi_mcfg.c
    ../kernel/drivers/acpi_madt.c
)
target_include_directories(duckos_firmware_runtime PUBLIC
    kernel/src ../kernel/drivers
)
set_target_properties(duckos_firmware_runtime PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(duckos_firmware_runtime PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_firmware_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_executable(duckos_firmware_runtime_tests kernel/tests/test_firmware_runtime.c)
target_link_libraries(duckos_firmware_runtime_tests PRIVATE duckos_firmware_runtime)
target_include_directories(duckos_firmware_runtime_tests PRIVATE
    kernel/src ../kernel/drivers ../include/duck
)
set_target_properties(duckos_firmware_runtime_tests PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(duckos_firmware_runtime_tests PRIVATE /W4 /sdl)
else()
    target_compile_options(duckos_firmware_runtime_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
add_test(NAME duckos-acpi-firmware-discovery COMMAND duckos_firmware_runtime_tests)


# Focused host contract tests for the bounded, freestanding initramfs reader.
if(BUILD_TESTING)
    add_executable(duckos_initramfs_reader_tests
        tests/test_initramfs_validator.c
        kernel/src/initramfs.c
    )
    target_include_directories(duckos_initramfs_reader_tests PRIVATE kernel/src)
    set_target_properties(duckos_initramfs_reader_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(duckos_initramfs_reader_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(duckos_initramfs_reader_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME duckos-initramfs-reader-contracts
        COMMAND duckos_initramfs_reader_tests)
endif()


# DAK sovereign system-layer catalogue and deny-by-default admission tests.
# This host target exercises the same catalogue used by the Reaper kernel policy.
add_library(dak_sovereign_system_layer STATIC
    ../system_layer.c
    ../include/dak/system_layer.h
)
target_include_directories(dak_sovereign_system_layer PUBLIC ../include)
set_target_properties(dak_sovereign_system_layer PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(dak_sovereign_system_layer PRIVATE /W4 /sdl)
else()
    target_compile_options(dak_sovereign_system_layer PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(dak_sovereign_system_layer_tests ../../tests/test_system_layer.c)
    target_link_libraries(dak_sovereign_system_layer_tests PRIVATE dak_sovereign_system_layer)
    set_target_properties(dak_sovereign_system_layer_tests PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(dak_sovereign_system_layer_tests PRIVATE /W4 /sdl)
    else()
        target_compile_options(dak_sovereign_system_layer_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
    endif()
    add_test(NAME dak-sovereign-system-layer-c11
        COMMAND dak_sovereign_system_layer_tests)
endif()
