#ifndef DUCK_NATIVE_PCI_DRIVER_PLATFORM_H
#define DUCK_NATIVE_PCI_DRIVER_PLATFORM_H

#include "pci.h"
#include "hw_resources.h"

struct duck_xhci_runtime;
struct duck_e1000_runtime;

typedef struct duck_native_pci_driver_platform {
    dak_mmio_manager *mmio_manager;
    dak_dma_manager *dma_manager;
    const dak_pci_config_ops *config_ops;
    struct duck_xhci_runtime *xhci_runtime;
    struct duck_e1000_runtime *e1000_runtime;
} duck_native_pci_driver_platform;

#endif
