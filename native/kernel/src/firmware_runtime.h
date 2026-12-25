#ifndef DUCK_NATIVE_FIRMWARE_RUNTIME_H
#define DUCK_NATIVE_FIRMWARE_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#include "../../../include/duck/limine_abi.h"
#include "acpi_madt.h"
#include "acpi_mcfg.h"

typedef struct duck_native_firmware_runtime {
    dak_acpi_madt_info madt;
    dak_pci_ecam_allocation mcfg[DAK_ACPI_MCFG_MAX_ALLOCATIONS];
    size_t mcfg_count;
    uint64_t rsdp_physical;
    dak_acpi_mcfg_status madt_status;
    dak_acpi_mcfg_status mcfg_status;
    uint32_t rsdp_valid;
    uint32_t madt_valid;
    uint32_t mcfg_valid;
} duck_native_firmware_runtime;

int duck_native_firmware_discover(
    const void *rsdp_address,
    const struct limine_memmap_response *memory_map,
    uint64_t hhdm_offset,
    duck_native_firmware_runtime *runtime
);

#endif
