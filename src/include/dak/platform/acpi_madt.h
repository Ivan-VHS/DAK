#ifndef DAK_ACPI_MADT_H
#define DAK_ACPI_MADT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ACPI_MADT_ABI 1u
#define DAK_ACPI_MADT_MAX_PROCESSORS 256u
#define DAK_ACPI_MADT_MAX_IO_APICS 16u
#define DAK_ACPI_MADT_MAX_ISO 32u
#define DAK_ACPI_MADT_MAX_NMI 32u

typedef enum dak_acpi_status {
    DAK_ACPI_OK = 0,
    DAK_ACPI_INVALID_ARGUMENT = 1,
    DAK_ACPI_INVALID_SIGNATURE = 2,
    DAK_ACPI_INVALID_LENGTH = 3,
    DAK_ACPI_BAD_CHECKSUM = 4,
    DAK_ACPI_MALFORMED_ENTRY = 5,
    DAK_ACPI_CAPACITY = 6,
    DAK_ACPI_INVALID_TOPOLOGY = 7,
    DAK_ACPI_UNSUPPORTED_FLAGS = 8
} dak_acpi_status;

typedef struct dak_acpi_processor {
    uint32_t processor_uid;
    uint32_t apic_id;
    uint32_t flags;
    bool x2apic;
} dak_acpi_processor;

typedef struct dak_acpi_io_apic {
    uint8_t id;
    uint32_t physical_address;
    uint32_t global_system_interrupt_base;
} dak_acpi_io_apic;

typedef struct dak_acpi_interrupt_override {
    uint8_t bus;
    uint8_t source_irq;
    uint32_t global_system_interrupt;
    uint16_t flags;
} dak_acpi_interrupt_override;

typedef struct dak_acpi_nmi_source {
    uint16_t flags;
    uint32_t global_system_interrupt;
} dak_acpi_nmi_source;

typedef struct dak_acpi_local_apic_nmi {
    uint32_t processor_uid;
    uint16_t flags;
    uint8_t lint;
    bool x2apic;
} dak_acpi_local_apic_nmi;

typedef struct dak_acpi_madt_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t table_revision;
    uint32_t madt_flags;
    uint64_t local_apic_address;
    dak_acpi_processor processors[DAK_ACPI_MADT_MAX_PROCESSORS];
    dak_acpi_io_apic io_apics[DAK_ACPI_MADT_MAX_IO_APICS];
    dak_acpi_interrupt_override overrides[DAK_ACPI_MADT_MAX_ISO];
    dak_acpi_nmi_source nmi_sources[DAK_ACPI_MADT_MAX_NMI];
    dak_acpi_local_apic_nmi local_nmis[DAK_ACPI_MADT_MAX_NMI];
    uint32_t processor_count;
    uint32_t io_apic_count;
    uint32_t override_count;
    uint32_t nmi_source_count;
    uint32_t local_nmi_count;
} dak_acpi_madt_v1;

/* Parses a supplied table snapshot; it does not access physical memory or MMIO. */
dak_acpi_status dak_acpi_madt_parse(
    const uint8_t *table_bytes,
    size_t available_bytes,
    dak_acpi_madt_v1 *out_madt
);
const char *dak_acpi_status_name(dak_acpi_status status);

#ifdef __cplusplus
}
#endif

#endif
