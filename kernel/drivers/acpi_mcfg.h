#ifndef DAK_KERNEL_ACPI_MCFG_H
#define DAK_KERNEL_ACPI_MCFG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ACPI_MCFG_MAX_ALLOCATIONS 16u
#define DAK_ACPI_TABLE_MAX_LENGTH (1024u * 1024u)

typedef enum dak_acpi_mcfg_status {
    DAK_ACPI_MCFG_OK = 0,
    DAK_ACPI_MCFG_INVALID_ARGUMENT = -1,
    DAK_ACPI_MCFG_BAD_RSDP = -2,
    DAK_ACPI_MCFG_BAD_ROOT_TABLE = -3,
    DAK_ACPI_MCFG_NOT_FOUND = -4,
    DAK_ACPI_MCFG_BAD_MCFG = -5,
    DAK_ACPI_MCFG_CAPACITY = -6
} dak_acpi_mcfg_status;

typedef struct dak_pci_ecam_allocation {
    uint64_t base;
    uint16_t segment;
    uint8_t start_bus;
    uint8_t end_bus;
} dak_pci_ecam_allocation;

typedef const uint8_t *(*dak_acpi_map_physical_fn)(
    void *context, uint64_t physical_address, size_t length);

typedef struct dak_acpi_map_ops {
    void *context;
    dak_acpi_map_physical_fn map;
} dak_acpi_map_ops;

/*
 * Parses RSDP -> XSDT/RSDT -> MCFG using a caller-supplied bounded physical
 * mapper. Firmware pointers and lengths are untrusted. No table is modified.
 */
dak_acpi_mcfg_status dak_acpi_mcfg_discover(
    const void *rsdp,
    const dak_acpi_map_ops *map_ops,
    dak_pci_ecam_allocation *allocations,
    size_t capacity,
    size_t *out_count
);

#ifdef __cplusplus
}
#endif

#endif
