#ifndef DUCKOS_PCI_PROBE_H
#define DUCKOS_PCI_PROBE_H
#include <stddef.h>
#include <stdint.h>
#include "device_registry.h"
typedef enum {
    DUCK_PCI_PROBE_OK = 0,
    DUCK_PCI_PROBE_INVALID_ARGUMENT,
    DUCK_PCI_PROBE_REGISTRY_FULL
} duck_pci_probe_status;
duck_pci_probe_status duck_pci_probe_legacy_config(
    duck_device_registry *registry,
    size_t *devices_found,
    size_t *buses_scanned
);
#endif
