#ifndef DAK_KERNEL_ACPI_MADT_H
#define DAK_KERNEL_ACPI_MADT_H

#include <stddef.h>
#include <stdint.h>

#include "acpi_mcfg.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ACPI_MADT_MAX_PROCESSORS 128u
#define DAK_ACPI_MADT_MAX_IOAPICS 8u
#define DAK_ACPI_MADT_MAX_OVERRIDES 32u

typedef struct dak_acpi_madt_processor {
    uint32_t apic_id;
    uint32_t flags;
    uint32_t acpi_uid;
} dak_acpi_madt_processor;

typedef struct dak_acpi_madt_ioapic {
    uint8_t id;
    uint32_t mmio_address;
    uint32_t global_irq_base;
} dak_acpi_madt_ioapic;

typedef struct dak_acpi_madt_override {
    uint8_t bus;
    uint8_t source_irq;
    uint32_t global_irq;
    uint16_t flags;
} dak_acpi_madt_override;

typedef struct dak_acpi_madt_info {
    uint64_t local_apic_address;
    uint32_t flags;
    size_t processor_count;
    size_t ioapic_count;
    size_t override_count;
    dak_acpi_madt_processor processors[DAK_ACPI_MADT_MAX_PROCESSORS];
    dak_acpi_madt_ioapic ioapics[DAK_ACPI_MADT_MAX_IOAPICS];
    dak_acpi_madt_override overrides[DAK_ACPI_MADT_MAX_OVERRIDES];
} dak_acpi_madt_info;

/* Parses the ACPI MADT through the same bounded RSDP physical mapper as MCFG. */
dak_acpi_mcfg_status dak_acpi_madt_discover(
    const void *rsdp,
    const dak_acpi_map_ops *map_ops,
    dak_acpi_madt_info *info
);

#ifdef __cplusplus
}
#endif

#endif
