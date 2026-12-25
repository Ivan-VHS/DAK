#ifndef DAK_KERNEL_PCI_H
#define DAK_KERNEL_PCI_H

#include "device.h"
#include "acpi_mcfg.h"
#include "page_table.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PCI_MAX_FUNCTIONS 512u
#define DAK_PCI_CONFIG_SPACE_SIZE 256u
#define DAK_PCI_EXTENDED_CONFIG_SPACE_SIZE 4096u
#define DAK_PCI_MAX_BARS 6u
#define DAK_PCI_EXT_CAP_MAX_RECORDED 16u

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
    uint16_t config_space_size;
    uint16_t reserved;
    int (*write32)(void *context, uint8_t bus, uint8_t device,
                   uint8_t function, uint16_t offset, uint32_t value);
} dak_pci_config_ops;

typedef struct dak_pci_bar {
    uint64_t base;
    uint32_t type;
    uint8_t assigned;
    uint8_t prefetchable;
    uint8_t consumes_next;
    uint8_t sizing_valid;
    uint64_t size;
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
    uint16_t pcie_extended_capability_count;
    uint16_t pcie_extended_capability_ids[DAK_PCI_EXT_CAP_MAX_RECORDED];
    dak_pci_bar bars[DAK_PCI_MAX_BARS];
    void *platform_context;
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

/* Safely size implemented BAR windows. The helper disables I/O, MEM and
 * bus-master decoding, preserves all BAR values, then restores the command
 * register. It performs no base-address allocation or programming. */
dak_pci_status dak_pci_size_bars(
    const dak_pci_config_ops *ops,
    dak_pci_function *functions,
    size_t count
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

/*
 * ECAM-first adapter. The callback maps one bus at a time into a guarded,
 * uncached 1 MiB kernel window, then falls back to mechanism #1 for buses not
 * described by segment-0 MCFG allocations or where safe mapping is unavailable.
 */
void dak_pci_x86_64_config_ops_with_ecam(
    dak_pci_config_ops *ops,
    duckos_page_table_space *page_tables,
    uint64_t hhdm_offset,
    const dak_pci_ecam_allocation *allocations,
    size_t allocation_count
);

#ifdef __cplusplus
}
#endif

#endif
