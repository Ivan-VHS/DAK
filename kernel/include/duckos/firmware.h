#ifndef DUCKOS_FIRMWARE_H
#define DUCKOS_FIRMWARE_H

#include <stddef.h>
#include <stdint.h>

#include "boot_info.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_FIRMWARE_MAX_CPUS 64U
#define DAK_FIRMWARE_ACPI_MAX_TABLES 128U
#define DAK_FIRMWARE_SMBIOS_MAX_BYTES (1024U * 1024U)
#define DAK_FIRMWARE_SMBIOS_MAX_RECORDS 4096U

typedef enum {
    DAK_FIRMWARE_OK = 0,
    DAK_FIRMWARE_INVALID_ARGUMENT,
    DAK_FIRMWARE_NOT_PRESENT,
    DAK_FIRMWARE_BAD_POINTER,
    DAK_FIRMWARE_OUT_OF_RANGE,
    DAK_FIRMWARE_BAD_SIGNATURE,
    DAK_FIRMWARE_BAD_CHECKSUM,
    DAK_FIRMWARE_BAD_LENGTH,
    DAK_FIRMWARE_MALFORMED,
    DAK_FIRMWARE_LIMIT_REACHED
} dak_firmware_status;

typedef enum {
    DAK_FIRMWARE_CPU_APIC = 0,
    DAK_FIRMWARE_CPU_X2APIC = 1
} dak_firmware_cpu_source;

typedef struct {
    uint32_t apic_id;
    uint32_t acpi_uid;
    uint32_t flags;
    uint8_t source;
    uint8_t reserved[3];
} dak_firmware_cpu;

typedef struct {
    const void *rsdp;
    const void *smbios_entry_32;
    const void *smbios_entry_64;
    uint64_t hhdm_offset;
    const dakos_memory_region *memory_regions;
    size_t memory_region_count;
} dak_firmware_sources;

typedef struct {
    uint8_t present;
    uint8_t rsdp_revision;
    uint8_t xsdt_used;
    uint8_t madt_present;
    uint32_t acpi_table_count;
    uint32_t madt_processor_entries;
    uint32_t madt_enabled_processors;
    uint32_t madt_io_apic_count;
    uint32_t cpu_count;
    uint8_t cpu_list_truncated;
    uint8_t fadt_present;
    uint8_t fadt_preferred_profile;
    uint8_t fadt_hardware_reduced;
    uint8_t fadt_low_power_s0_idle;
    uint8_t reserved[3];
    uint64_t local_apic_address;
    dak_firmware_cpu cpus[DAK_FIRMWARE_MAX_CPUS];
    dak_firmware_status status;
} dak_firmware_acpi_inventory;

typedef struct {
    uint8_t present;
    uint8_t major_version;
    uint8_t minor_version;
    uint8_t document_revision;
    uint8_t entry_point_revision;
    uint8_t entry_point_is_64_bit;
    uint16_t reserved;
    uint32_t table_bytes;
    uint32_t structure_count;
    dak_firmware_status status;
} dak_firmware_smbios_inventory;

typedef struct {
    dak_firmware_status status;
    dak_firmware_acpi_inventory acpi;
    dak_firmware_smbios_inventory smbios;
} dak_firmware_inventory;

/*
 * Parses only firmware ranges mapped by the Limine base-revision-6 contract.
 * RSDP/SMBIOS pointers and ACPI/SMBIOS child addresses are treated as
 * HHDM/physical addresses respectively. No firmware memory is modified.
 */
dak_firmware_status dak_firmware_discover(
    const dak_firmware_sources *sources,
    dak_firmware_inventory *inventory);

const char *dak_firmware_status_name(dak_firmware_status status);

#ifdef __cplusplus
}
#endif
#endif
