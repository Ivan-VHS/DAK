#ifndef DUCK_PCI_ECAM_H
#define DUCK_PCI_ECAM_H

#include "duck_pci.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct duck_pci_ecam_window {
    uint64_t physical_base;
    uint16_t segment_group;
    uint8_t start_bus;
    uint8_t end_bus;
} duck_pci_ecam_window;

typedef struct duck_pci_ecam_mapping {
    const volatile uint8_t *virtual_base;
    uint64_t mapped_bytes;
    duck_pci_ecam_window window;
} duck_pci_ecam_mapping;

typedef enum duck_pci_ecam_status {
    DUCK_PCI_ECAM_OK = 0,
    DUCK_PCI_ECAM_INVALID_ARGUMENT = 1,
    DUCK_PCI_ECAM_INVALID_MCFG = 2,
    DUCK_PCI_ECAM_CHECKSUM_ERROR = 3,
    DUCK_PCI_ECAM_INVALID_WINDOW = 4,
    DUCK_PCI_ECAM_CAPACITY_EXHAUSTED = 5,
    DUCK_PCI_ECAM_MAPPING_TOO_SMALL = 6
} duck_pci_ecam_status;

/* Parse and validate an ACPI MCFG table into caller-owned ECAM windows. */
duck_pci_ecam_status duck_pci_ecam_parse_mcfg(
    const void *table,
    size_t available_bytes,
    duck_pci_ecam_window *windows,
    size_t capacity,
    size_t *window_count
);

/* Bind an already mapped, appropriately cache-typed ECAM virtual window. */
duck_pci_ecam_status duck_pci_ecam_bind(
    duck_pci_ecam_mapping *mapping,
    const duck_pci_ecam_window *window,
    const volatile void *mapped_base,
    uint64_t mapped_bytes
);

/* Compatible with duck_pci_config_ops.read32; supports extended config offsets. */
int duck_pci_ecam_read32(
    void *context,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
);

const char *duck_pci_ecam_status_name(duck_pci_ecam_status status);

#ifdef __cplusplus
}
#endif

#endif
