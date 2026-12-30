#ifndef DUCK_NATIVE_PCI_RUNTIME_H
#define DUCK_NATIVE_PCI_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#include "device_registry.h"
#include "pci.h"
#include "xhci.h"
#include "e1000.h"
#include "driver_platform.h"

#define DUCK_NATIVE_PCI_FUNCTION_LIMIT 128u

typedef enum duck_native_pci_status {
    DUCK_NATIVE_PCI_OK = 0,
    DUCK_NATIVE_PCI_TRUNCATED = 1,
    DUCK_NATIVE_PCI_INVALID_ARGUMENT = -1,
    DUCK_NATIVE_PCI_ENUMERATION_FAILED = -2,
    DUCK_NATIVE_PCI_BINDING_FAILED = -3,
    DUCK_NATIVE_PCI_REGISTRY_FAILED = -4
} duck_native_pci_status;

typedef struct duck_native_pci_runtime {
    dak_pci_function functions[DUCK_NATIVE_PCI_FUNCTION_LIMIT];
    dak_driver_registry driver_registry;
    dak_pci_binding_summary binding;
    size_t function_count;
    uint32_t scan_complete;
    uint32_t bar_sizing_complete;
    uint32_t truncated;
    duck_native_pci_driver_platform driver_platform;
    duck_xhci_runtime xhci;
    duck_e1000_runtime e1000;
} duck_native_pci_runtime;

duck_native_pci_status duck_native_pci_runtime_init(
    duck_native_pci_runtime *runtime,
    duck_device_registry *devices,
    const dak_pci_config_ops *config_ops,
    dak_mmio_manager *mmio_manager,
    dak_dma_manager *dma_manager
);

#endif
