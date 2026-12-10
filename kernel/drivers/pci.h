#ifndef DAK_KERNEL_PCI_H
#define DAK_KERNEL_PCI_H

#include "device.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PCI_MAX_FUNCTIONS 512u
#define DAK_PCI_CONFIG_SPACE_SIZE 256u
#define DAK_PCI_MAX_BARS 6u

typedef enum dak_pci_status {
    DAK_PCI_OK = 0,
    DAK_PCI_INVALID_ARGUMENT = -1,
    DAK_PCI_CAPACITY = -2,
    DAK_PCI_CONFIG_ERROR = -3,
    DAK_PCI_DRIVER_ERROR = -4
} dak_pci_status;

typedef enum dak_pci_bar_type {
    DAK_PCI_BAR_NONE = 0,
    DAK_PCI_BAR_IO = 1,
    DAK_PCI_BAR_MEMORY32 = 2,
    DAK_PCI_BAR_MEMORY64 = 3
} dak_pci_bar_type;

typedef struct dak_pci_config_ops {
    void *context;
    int (*read32)(
        void *context,
        uint8_t bus,
        uint8_t device,
        uint8_t function,
        uint16_t offset,
        uint32_t *value
    );
} dak_pci_config_ops;

typedef struct dak_pci_bar {
    uint64_t base;
    uint32_t type;
    uint8_t assigned;
    uint8_t prefetchable;
    uint8_t consumes_next;
    uint8_t reserved;
} dak_pci_bar;

typedef struct dak_pci_function {
    dak_device device;
    uint8_t bus;
    uint8_t device_number;
    uint8_t function;
    uint8_t header_type;
    uint8_t primary_bus;
    uint8_t secondary_bus;
    uint8_t subordinate_bus;
    uint8_t interrupt_line;
    uint8_t interrupt_pin;
    uint8_t bar_count;
    uint8_t bridge_topology_valid;
    uint8_t pcie_present;
    uint8_t pcie_capability_offset;
    uint8_t pcie_device_type;
    uint8_t pcie_capability_invalid;
    uint8_t reserved;
    dak_pci_bar bars[DAK_PCI_MAX_BARS];
} dak_pci_function;

typedef struct dak_pci_binding_summary {
    size_t discovered;
    size_t bound;
    size_t unbound;
    size_t failed;
} dak_pci_binding_summary;

/*
 * Enumerates assigned BDFs through a read-only configuration-space backend.
 * The first implementation scans conventional config space (256 bytes) for
 * all 256 buses. PCIe ECAM is a separate backend and is intentionally not
 * implied by this API.
 */
dak_pci_status dak_pci_enumerate(
    const dak_pci_config_ops *ops,
    dak_pci_function *functions,
    size_t capacity,
    size_t *out_count
);

/* Registers the standard PCI-to-PCI bridge topology driver. */
dak_driver_status dak_pci_register_builtin_drivers(
    dak_driver_registry *registry
);

/* Bind every discovered function to the most specific registered driver. */
dak_pci_status dak_pci_bind_all(
    dak_driver_registry *registry,
    dak_pci_function *functions,
    size_t count,
    dak_pci_binding_summary *summary
);

/* Ring-0 x86-64 legacy PCI configuration mechanism #1 adapter. */
void dak_pci_x86_64_config_ops(dak_pci_config_ops *ops);

#ifdef __cplusplus
}
#endif

#endif
