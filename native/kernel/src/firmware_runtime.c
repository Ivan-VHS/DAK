#include "firmware_runtime.h"

static int add_u64(uint64_t left, uint64_t right, uint64_t *out)
{
    if (out == NULL || left > UINT64_MAX - right) return 0;
    *out = left + right;
    return 1;
}

static void zero_bytes(void *object, size_t length)
{
    unsigned char *bytes = (unsigned char *)object;
    for (size_t i = 0u; i < length; ++i) bytes[i] = 0u;
}

typedef struct duck_acpi_mapper {
    const struct limine_memmap_response *memory_map;
    uint64_t hhdm_offset;
} duck_acpi_mapper;

static int allowed_memory_type(uint64_t type)
{
    return type == LIMINE_MEMMAP_RESERVED ||
           type == LIMINE_MEMMAP_ACPI_RECLAIMABLE ||
           type == LIMINE_MEMMAP_ACPI_NVS ||
           type == LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE ||
           type == LIMINE_MEMMAP_RESERVED_MAPPED;
}

static int range_is_allowed(
    const duck_acpi_mapper *mapper, uint64_t physical, size_t length)
{
    uint64_t end;
    if (mapper == NULL || mapper->memory_map == NULL ||
        mapper->memory_map->entries == NULL || length == 0u ||
        !add_u64(physical, (uint64_t)length, &end)) return 0;

    for (uint64_t i = 0u; i < mapper->memory_map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = mapper->memory_map->entries[i];
        uint64_t entry_end;
        if (entry == NULL || !allowed_memory_type(entry->type) ||
            !add_u64(entry->base, entry->length, &entry_end)) continue;
        if (physical >= entry->base && end <= entry_end) return 1;
    }
    return 0;
}

static const uint8_t *map_acpi_physical(
    void *context, uint64_t physical, size_t length)
{
    const duck_acpi_mapper *mapper = (const duck_acpi_mapper *)context;
    uint64_t virtual_address;
    if (!range_is_allowed(mapper, physical, length) ||
        !add_u64(mapper->hhdm_offset, physical, &virtual_address) ||
        virtual_address > (uint64_t)UINTPTR_MAX ||
        (uint64_t)length > (uint64_t)UINTPTR_MAX - virtual_address) return NULL;
    return (const uint8_t *)(uintptr_t)virtual_address;
}

static int rsdp_checksum_valid(const uint8_t *rsdp, size_t length)
{
    uint8_t sum = 0u;
    if (rsdp == NULL || length == 0u) return 0;
    for (size_t i = 0u; i < length; ++i) sum = (uint8_t)(sum + rsdp[i]);
    return sum == 0u;
}

static int validate_rsdp_prefix(const uint8_t *rsdp)
{
    if (rsdp == NULL) return 0;
    if (rsdp[0] != 'R' || rsdp[1] != 'S' || rsdp[2] != 'D' ||
        rsdp[3] != ' ' || rsdp[4] != 'P' || rsdp[5] != 'T' ||
        rsdp[6] != 'R' || rsdp[7] != ' ') return 0;
    return rsdp_checksum_valid(rsdp, 20u);
}

static int validate_rsdp_extended(const uint8_t *rsdp, size_t mapped_size,
                                  uint32_t *out_length)
{
    uint32_t length;
    if (rsdp == NULL || out_length == NULL || mapped_size < 36u ||
        rsdp[15] < 2u) return 0;
    length = (uint32_t)rsdp[20] |
        ((uint32_t)rsdp[21] << 8u) |
        ((uint32_t)rsdp[22] << 16u) |
        ((uint32_t)rsdp[23] << 24u);
    if (length < 36u || length > 4096u ||
        length > mapped_size || !rsdp_checksum_valid(rsdp, length)) return 0;
    *out_length = length;
    return 1;
}

int duck_native_firmware_discover(
    const void *rsdp_address,
    const struct limine_memmap_response *memory_map,
    uint64_t hhdm_offset,
    duck_native_firmware_runtime *runtime)
{
    duck_acpi_mapper mapper;
    dak_acpi_map_ops map_ops;
    uintptr_t rsdp_virtual;
    uint64_t physical;
    uint32_t rsdp_length = 20u;
    const uint8_t *rsdp;

    if (runtime == NULL || rsdp_address == NULL ||
        memory_map == NULL || memory_map->entries == NULL) return 0;
    zero_bytes(runtime, sizeof(*runtime));

    rsdp_virtual = (uintptr_t)rsdp_address;
    if ((uint64_t)rsdp_virtual >= hhdm_offset) {
        physical = (uint64_t)rsdp_virtual - hhdm_offset;
    } else {
        physical = (uint64_t)rsdp_virtual;
    }

    mapper.memory_map = memory_map;
    mapper.hhdm_offset = hhdm_offset;
    if (!range_is_allowed(&mapper, physical, 20u)) return 0;
    rsdp = map_acpi_physical(&mapper, physical, 20u);
    if (!validate_rsdp_prefix(rsdp)) return 0;

    if (rsdp[15] >= 2u) {
        if (!range_is_allowed(&mapper, physical, 36u)) return 0;
        rsdp = map_acpi_physical(&mapper, physical, 36u);
        if (!validate_rsdp_extended(rsdp, 36u, &rsdp_length)) return 0;
        if (!range_is_allowed(&mapper, physical, (size_t)rsdp_length)) return 0;
        rsdp = map_acpi_physical(&mapper, physical, (size_t)rsdp_length);
        if (rsdp == NULL) return 0;
    }

    map_ops.context = &mapper;
    map_ops.map = map_acpi_physical;
    runtime->rsdp_physical = physical;
    runtime->rsdp_valid = 1u;

    runtime->mcfg_status = dak_acpi_mcfg_discover(
        rsdp, &map_ops, runtime->mcfg,
        DAK_ACPI_MCFG_MAX_ALLOCATIONS, &runtime->mcfg_count);
    runtime->mcfg_valid = runtime->mcfg_status == DAK_ACPI_MCFG_OK ? 1u : 0u;

    runtime->madt_status = dak_acpi_madt_discover(
        rsdp, &map_ops, &runtime->madt);
    runtime->madt_valid = runtime->madt_status == DAK_ACPI_MCFG_OK ? 1u : 0u;
    return 1;
}
