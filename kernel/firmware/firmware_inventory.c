#include "duckos/firmware.h"

#include <limits.h>

#define ACPI_SDT_HEADER_BYTES 36U
#define ACPI_RSDP_V1_BYTES 20U
#define ACPI_RSDP_V2_BYTES 36U
#define ACPI_MAX_TABLE_BYTES (1024U * 1024U)
#define ACPI_MAX_RSDP_BYTES 4096U
#define SMBIOS2_ENTRY_MIN_BYTES 31U
#define SMBIOS3_ENTRY_MIN_BYTES 24U

typedef struct {
    const dak_firmware_sources *sources;
    dak_firmware_acpi_inventory *inventory;
} acpi_parser;

static uint16_t read_u16(const uint8_t *bytes) {
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8U));
}

static uint32_t read_u32(const uint8_t *bytes) {
    return (uint32_t)bytes[0] |
        ((uint32_t)bytes[1] << 8U) |
        ((uint32_t)bytes[2] << 16U) |
        ((uint32_t)bytes[3] << 24U);
}

static uint64_t read_u64(const uint8_t *bytes) {
    return (uint64_t)read_u32(bytes) |
        ((uint64_t)read_u32(bytes + 4U) << 32U);
}

static uint8_t checksum8(const uint8_t *bytes, size_t length) {
    uint8_t sum = 0U;
    for (size_t i = 0U; i < length; ++i) {
        sum = (uint8_t)(sum + bytes[i]);
    }
    return sum;
}

static int signature_equal(const uint8_t *bytes, const char *signature, size_t length) {
    for (size_t i = 0U; i < length; ++i) {
        if (bytes[i] != (uint8_t)signature[i]) return 0;
    }
    return 1;
}

static int region_type_allowed(uint32_t type, int smbios) {
    if (smbios != 0) return type == (uint32_t)DAK_MEMORY_RESERVED_MAPPED;
    return type == (uint32_t)DAK_MEMORY_ACPI_RECLAIMABLE ||
        type == (uint32_t)DAK_MEMORY_ACPI_NVS ||
        type == (uint32_t)DAK_MEMORY_RESERVED_MAPPED;
}

static int range_end_u64(uint64_t base, uint64_t length, uint64_t *end) {
    if (length == 0U || end == NULL || base > UINT64_MAX - length) return 0;
    *end = base + length;
    return 1;
}

static int mapped_range_allowed(
    const dak_firmware_sources *sources, uint64_t physical,
    uint64_t length, int smbios) {
    uint64_t end;
    uint64_t cursor;
    if (sources == NULL || sources->memory_regions == NULL ||
        sources->memory_region_count == 0U ||
        sources->memory_region_count > DAK_BOOT_MAX_MEMORY_REGIONS ||
        !range_end_u64(physical, length, &end)) return 0;
    cursor = physical;
    for (size_t i = 0U; i < sources->memory_region_count && cursor < end; ++i) {
        const dakos_memory_region *region = &sources->memory_regions[i];
        uint64_t region_end;
        if (!range_end_u64(region->base, region->length, &region_end)) return 0;
        if (region_end <= cursor) continue;
        if (region->base > cursor || !region_type_allowed(region->type, smbios)) return 0;
        cursor = region_end < end ? region_end : end;
    }
    return cursor == end;
}

static int pointer_to_physical(
    const dak_firmware_sources *sources, const void *pointer, uint64_t *physical) {
    const uintptr_t address = (uintptr_t)pointer;
    if (sources == NULL || pointer == NULL || physical == NULL ||
        (uint64_t)address < sources->hhdm_offset) return 0;
    *physical = (uint64_t)address - sources->hhdm_offset;
    return 1;
}

static const uint8_t *map_physical_range(
    const dak_firmware_sources *sources, uint64_t physical,
    uint64_t length, int smbios) {
    uint64_t virtual_address;
    if (!mapped_range_allowed(sources, physical, length, smbios) ||
        physical > UINT64_MAX - sources->hhdm_offset) return NULL;
    virtual_address = physical + sources->hhdm_offset;
    if (virtual_address > (uint64_t)UINTPTR_MAX) return NULL;
    return (const uint8_t *)(uintptr_t)virtual_address;
}

static dak_firmware_status validate_sdt(
    const dak_firmware_sources *sources, uint64_t physical,
    const char expected_signature[4], const uint8_t **table,
    uint32_t *table_length) {
    const uint8_t *header;
    const uint8_t *full_table;
    uint32_t length;
    if (table == NULL || table_length == NULL) return DAK_FIRMWARE_INVALID_ARGUMENT;
    header = map_physical_range(sources, physical, ACPI_SDT_HEADER_BYTES, 0);
    if (header == NULL) return DAK_FIRMWARE_OUT_OF_RANGE;
    if (expected_signature != NULL && !signature_equal(header, expected_signature, 4U))
        return DAK_FIRMWARE_BAD_SIGNATURE;
    length = read_u32(header + 4U);
    if (length < ACPI_SDT_HEADER_BYTES || length > ACPI_MAX_TABLE_BYTES)
        return DAK_FIRMWARE_BAD_LENGTH;
    full_table = map_physical_range(sources, physical, length, 0);
    if (full_table == NULL) return DAK_FIRMWARE_OUT_OF_RANGE;
    if (checksum8(full_table, (size_t)length) != 0U)
        return DAK_FIRMWARE_BAD_CHECKSUM;
    *table = full_table;
    *table_length = length;
    return DAK_FIRMWARE_OK;
}

static int add_madt_cpu(
    dak_firmware_acpi_inventory *inventory, uint32_t apic_id,
    uint32_t uid, uint32_t flags, dak_firmware_cpu_source source) {
    if ((flags & UINT32_C(3)) == 0U) return 1;
    for (uint32_t i = 0U; i < inventory->cpu_count; ++i) {
        if (inventory->cpus[i].apic_id == apic_id) return 0;
    }
    if (inventory->cpu_count >= DAK_FIRMWARE_MAX_CPUS) {
        inventory->cpu_list_truncated = 1U;
        return 1;
    }
    dak_firmware_cpu *cpu = &inventory->cpus[inventory->cpu_count++];
    cpu->apic_id = apic_id;
    cpu->acpi_uid = uid;
    cpu->flags = flags;
    cpu->source = (uint8_t)source;
    return 1;
}

static dak_firmware_status parse_madt(
    const uint8_t *table, uint32_t length,
    dak_firmware_acpi_inventory *inventory) {
    uint32_t offset = 44U;
    if (length < offset) return DAK_FIRMWARE_BAD_LENGTH;
    inventory->madt_present = 1U;
    inventory->local_apic_address = read_u32(table + 36U);
    while (offset < length) {
        const uint8_t *entry;
        uint8_t type;
        uint8_t entry_length;
        if (length - offset < 2U) return DAK_FIRMWARE_MALFORMED;
        entry = table + offset;
        type = entry[0];
        entry_length = entry[1];
        if (entry_length < 2U || (uint32_t)entry_length > length - offset)
            return DAK_FIRMWARE_MALFORMED;
        if (type == 0U) {
            if (entry_length < 8U) return DAK_FIRMWARE_BAD_LENGTH;
            ++inventory->madt_processor_entries;
            const uint32_t flags = read_u32(entry + 4U);
            if ((flags & 1U) != 0U) ++inventory->madt_enabled_processors;
            if (add_madt_cpu(
                    inventory, entry[3], entry[2], flags, DAK_FIRMWARE_CPU_APIC) == 0)
                return DAK_FIRMWARE_MALFORMED;
        } else if (type == 1U) {
            if (entry_length < 12U) return DAK_FIRMWARE_BAD_LENGTH;
            ++inventory->madt_io_apic_count;
        } else if (type == 5U) {
            if (entry_length < 12U) return DAK_FIRMWARE_BAD_LENGTH;
            inventory->local_apic_address = read_u64(entry + 4U);
        } else if (type == 9U) {
            if (entry_length < 16U) return DAK_FIRMWARE_BAD_LENGTH;
            ++inventory->madt_processor_entries;
            const uint32_t flags = read_u32(entry + 8U);
            if ((flags & 1U) != 0U) ++inventory->madt_enabled_processors;
            if (add_madt_cpu(inventory, read_u32(entry + 4U),
                             read_u32(entry + 12U), flags,
                             DAK_FIRMWARE_CPU_X2APIC) == 0)
                return DAK_FIRMWARE_MALFORMED;
        }
        offset += (uint32_t)entry_length;
    }
    return DAK_FIRMWARE_OK;
}

static dak_firmware_status parse_fadt(
    const uint8_t *table, uint32_t length,
    dak_firmware_acpi_inventory *inventory) {
    uint32_t flags;
    if (length < 116U) return DAK_FIRMWARE_BAD_LENGTH;
    inventory->fadt_present = 1U;
    inventory->fadt_preferred_profile = table[45U];
    flags = read_u32(table + 112U);
    inventory->fadt_hardware_reduced =
        (uint8_t)((flags & (UINT32_C(1) << 20U)) != 0U);
    inventory->fadt_low_power_s0_idle =
        (uint8_t)((flags & (UINT32_C(1) << 21U)) != 0U);
    return DAK_FIRMWARE_OK;
}

static dak_firmware_status parse_acpi(
    const dak_firmware_sources *sources,
    dak_firmware_acpi_inventory *inventory) {
    const uint8_t *rsdp;
    const uint8_t *root;
    uint64_t rsdp_physical;
    uint64_t root_physical;
    uint32_t root_length;
    uint32_t entry_size;
    uint8_t revision;
    int has_xsdt;

    if (sources->rsdp == NULL) return DAK_FIRMWARE_NOT_PRESENT;
    if (!pointer_to_physical(sources, sources->rsdp, &rsdp_physical))
        return DAK_FIRMWARE_BAD_POINTER;
    rsdp = map_physical_range(sources, rsdp_physical, ACPI_RSDP_V1_BYTES, 0);
    if (rsdp == NULL) return DAK_FIRMWARE_OUT_OF_RANGE;
    if (!signature_equal(rsdp, "RSD PTR ", 8U)) return DAK_FIRMWARE_BAD_SIGNATURE;
    if (checksum8(rsdp, ACPI_RSDP_V1_BYTES) != 0U) return DAK_FIRMWARE_BAD_CHECKSUM;

    revision = rsdp[15U];
    if (revision >= 2U) {
        const uint8_t *extended;
        rsdp = map_physical_range(sources, rsdp_physical, ACPI_RSDP_V2_BYTES, 0);
        if (rsdp == NULL) return DAK_FIRMWARE_OUT_OF_RANGE;
        const uint32_t extended_length = read_u32(rsdp + 20U);
        if (extended_length < ACPI_RSDP_V2_BYTES || extended_length > ACPI_MAX_RSDP_BYTES)
            return DAK_FIRMWARE_BAD_LENGTH;
        extended = map_physical_range(sources, rsdp_physical, extended_length, 0);
        if (extended == NULL) return DAK_FIRMWARE_OUT_OF_RANGE;
        if (checksum8(extended, (size_t)extended_length) != 0U)
            return DAK_FIRMWARE_BAD_CHECKSUM;
        rsdp = extended;
    }

    inventory->present = 1U;
    inventory->rsdp_revision = revision;
    const uint64_t rsdt_physical = (uint64_t)read_u32(rsdp + 16U);
    has_xsdt = revision >= 2U && read_u64(rsdp + 24U) != 0U;
    inventory->xsdt_used = (uint8_t)has_xsdt;
    root_physical = has_xsdt != 0 ? read_u64(rsdp + 24U) : rsdt_physical;
    if (root_physical == 0U && rsdt_physical != 0U) {
        has_xsdt = 0;
        root_physical = rsdt_physical;
        inventory->xsdt_used = 0U;
    }
    if (root_physical == 0U) return DAK_FIRMWARE_NOT_PRESENT;

    dak_firmware_status root_status = validate_sdt(
        sources, root_physical, has_xsdt != 0 ? "XSDT" : "RSDT", &root, &root_length);
    if (root_status != DAK_FIRMWARE_OK && has_xsdt != 0 && rsdt_physical != 0U) {
        root_physical = rsdt_physical;
        root_status = validate_sdt(
            sources, root_physical, "RSDT", &root, &root_length);
        if (root_status == DAK_FIRMWARE_OK) {
            has_xsdt = 0;
            inventory->xsdt_used = 0U;
        }
    }
    if (root_status != DAK_FIRMWARE_OK) return root_status;
    entry_size = has_xsdt != 0 ? 8U : 4U;
    if ((root_length - ACPI_SDT_HEADER_BYTES) % entry_size != 0U)
        return DAK_FIRMWARE_MALFORMED;
    const uint32_t entries = (root_length - ACPI_SDT_HEADER_BYTES) / entry_size;
    if (entries > DAK_FIRMWARE_ACPI_MAX_TABLES) return DAK_FIRMWARE_LIMIT_REACHED;

    for (uint32_t i = 0U; i < entries; ++i) {
        const uint8_t *slot = root + ACPI_SDT_HEADER_BYTES + (i * entry_size);
        const uint64_t table_physical = has_xsdt != 0
            ? read_u64(slot) : (uint64_t)read_u32(slot);
        const uint8_t *table;
        uint32_t table_length;
        if (table_physical == 0U) continue;
        const dak_firmware_status table_status =
            validate_sdt(sources, table_physical, NULL, &table, &table_length);
        if (table_status != DAK_FIRMWARE_OK) return table_status;
        ++inventory->acpi_table_count;
        if (signature_equal(table, "APIC", 4U)) {
            const dak_firmware_status status = parse_madt(table, table_length, inventory);
            if (status != DAK_FIRMWARE_OK) return status;
        } else if (signature_equal(table, "FACP", 4U)) {
            const dak_firmware_status status = parse_fadt(table, table_length, inventory);
            if (status != DAK_FIRMWARE_OK) return status;
        }
    }
    return DAK_FIRMWARE_OK;
}

static dak_firmware_status validate_smbios_table(
    const dak_firmware_sources *sources, uint64_t table_physical,
    uint32_t table_limit, uint32_t expected_structures,
    dak_firmware_smbios_inventory *inventory) {
    const uint8_t *table;
    uint32_t offset = 0U;
    uint32_t count = 0U;
    int end_marker_seen = 0;
    if (table_limit == 0U || table_limit > DAK_FIRMWARE_SMBIOS_MAX_BYTES)
        return DAK_FIRMWARE_BAD_LENGTH;
    table = map_physical_range(sources, table_physical, table_limit, 1);
    if (table == NULL) return DAK_FIRMWARE_OUT_OF_RANGE;
    while (offset < table_limit && count < DAK_FIRMWARE_SMBIOS_MAX_RECORDS) {
        const uint8_t *record = table + offset;
        uint8_t type;
        uint8_t formatted_length;
        uint32_t strings_end;
        uint32_t terminator = 0U;
        if (table_limit - offset < 4U) return DAK_FIRMWARE_MALFORMED;
        type = record[0];
        formatted_length = record[1];
        if (formatted_length < 4U ||
            (uint32_t)formatted_length > table_limit - offset)
            return DAK_FIRMWARE_MALFORMED;
        strings_end = offset + (uint32_t)formatted_length;
        while (strings_end + 1U < table_limit) {
            if (table[strings_end] == 0U && table[strings_end + 1U] == 0U) {
                terminator = strings_end + 2U;
                break;
            }
            ++strings_end;
        }
        if (terminator == 0U) return DAK_FIRMWARE_MALFORMED;
        offset = terminator;
        ++count;
        if (type == 127U) {
            end_marker_seen = 1;
            break;
        }
    }
    if (end_marker_seen == 0) return DAK_FIRMWARE_MALFORMED;
    if (expected_structures != 0U && count != expected_structures)
        return DAK_FIRMWARE_MALFORMED;
    inventory->table_bytes = offset;
    inventory->structure_count = count;
    return DAK_FIRMWARE_OK;
}

static dak_firmware_status parse_smbios3(
    const dak_firmware_sources *sources, const void *entry_pointer,
    dak_firmware_smbios_inventory *inventory) {
    const uint8_t *entry;
    uint64_t entry_physical;
    uint32_t length;
    uint32_t table_limit;
    uint64_t table_physical;
    dak_firmware_status status;
    if (!pointer_to_physical(sources, entry_pointer, &entry_physical))
        return DAK_FIRMWARE_BAD_POINTER;
    entry = map_physical_range(sources, entry_physical, SMBIOS3_ENTRY_MIN_BYTES, 1);
    if (entry == NULL) return DAK_FIRMWARE_OUT_OF_RANGE;
    if (!signature_equal(entry, "_SM3_", 5U)) return DAK_FIRMWARE_BAD_SIGNATURE;
    length = entry[6U];
    if (length < SMBIOS3_ENTRY_MIN_BYTES || length > 64U)
        return DAK_FIRMWARE_BAD_LENGTH;
    entry = map_physical_range(sources, entry_physical, length, 1);
    if (entry == NULL) return DAK_FIRMWARE_OUT_OF_RANGE;
    if (checksum8(entry, length) != 0U) return DAK_FIRMWARE_BAD_CHECKSUM;
    table_limit = read_u32(entry + 12U);
    table_physical = read_u64(entry + 16U);
    status = validate_smbios_table(
        sources, table_physical, table_limit, 0U, inventory);
    if (status != DAK_FIRMWARE_OK) return status;
    inventory->major_version = entry[7U];
    inventory->minor_version = entry[8U];
    inventory->document_revision = entry[9U];
    inventory->entry_point_revision = entry[10U];
    inventory->entry_point_is_64_bit = 1U;
    inventory->present = 1U;
    return DAK_FIRMWARE_OK;
}

static dak_firmware_status parse_smbios2(
    const dak_firmware_sources *sources, const void *entry_pointer,
    dak_firmware_smbios_inventory *inventory) {
    const uint8_t *entry;
    uint64_t entry_physical;
    uint32_t length;
    uint32_t table_length;
    uint32_t table_physical;
    uint16_t expected_structures;
    dak_firmware_status status;
    if (!pointer_to_physical(sources, entry_pointer, &entry_physical))
        return DAK_FIRMWARE_BAD_POINTER;
    entry = map_physical_range(sources, entry_physical, SMBIOS2_ENTRY_MIN_BYTES, 1);
    if (entry == NULL) return DAK_FIRMWARE_OUT_OF_RANGE;
    if (!signature_equal(entry, "_SM_", 4U)) return DAK_FIRMWARE_BAD_SIGNATURE;
    length = entry[5U];
    if (length < SMBIOS2_ENTRY_MIN_BYTES || length > 64U)
        return DAK_FIRMWARE_BAD_LENGTH;
    entry = map_physical_range(sources, entry_physical, length, 1);
    if (entry == NULL) return DAK_FIRMWARE_OUT_OF_RANGE;
    if (checksum8(entry, length) != 0U ||
        !signature_equal(entry + 16U, "_DMI_", 5U) ||
        checksum8(entry + 16U, 15U) != 0U)
        return DAK_FIRMWARE_BAD_CHECKSUM;
    table_length = (uint32_t)read_u16(entry + 22U);
    table_physical = read_u32(entry + 24U);
    expected_structures = read_u16(entry + 28U);
    status = validate_smbios_table(
        sources, table_physical, table_length, expected_structures, inventory);
    if (status != DAK_FIRMWARE_OK) return status;
    inventory->major_version = entry[6U];
    inventory->minor_version = entry[7U];
    inventory->entry_point_revision = entry[10U];
    inventory->entry_point_is_64_bit = 0U;
    inventory->present = 1U;
    return DAK_FIRMWARE_OK;
}

static dak_firmware_status parse_smbios(
    const dak_firmware_sources *sources,
    dak_firmware_smbios_inventory *inventory) {
    dak_firmware_status status;
    if (sources->smbios_entry_64 == NULL && sources->smbios_entry_32 == NULL)
        return DAK_FIRMWARE_NOT_PRESENT;
    if (sources->smbios_entry_64 != NULL) {
        status = parse_smbios3(sources, sources->smbios_entry_64, inventory);
        if (status == DAK_FIRMWARE_OK) return status;
        if (sources->smbios_entry_32 == NULL) return status;
        inventory->present = 0U;
        inventory->table_bytes = 0U;
        inventory->structure_count = 0U;
        status = parse_smbios2(sources, sources->smbios_entry_32, inventory);
        return status;
    }
    return parse_smbios2(sources, sources->smbios_entry_32, inventory);
}

static int firmware_memory_map_valid(
    const dak_firmware_sources *sources) {
    uint64_t previous_end = 0U;
    if (sources == NULL || sources->memory_regions == NULL ||
        sources->memory_region_count == 0U ||
        sources->memory_region_count > DAK_BOOT_MAX_MEMORY_REGIONS) return 0;
    for (size_t i = 0U; i < sources->memory_region_count; ++i) {
        const dakos_memory_region *region = &sources->memory_regions[i];
        uint64_t end;
        if (region->flags != 0U ||
            region->type < (uint32_t)DAK_MEMORY_USABLE ||
            region->type > (uint32_t)DAK_MEMORY_RESERVED_MAPPED ||
            !range_end_u64(region->base, region->length, &end) ||
            (i != 0U && region->base < previous_end)) return 0;
        previous_end = end;
    }
    return 1;
}

dak_firmware_status dak_firmware_discover(
    const dak_firmware_sources *sources,
    dak_firmware_inventory *inventory) {
    if (sources == NULL || inventory == NULL) {
        return DAK_FIRMWARE_INVALID_ARGUMENT;
    }
    if (sources->memory_region_count != 0U &&
        !firmware_memory_map_valid(sources)) {
        return DAK_FIRMWARE_INVALID_ARGUMENT;
    }
    if ((sources->rsdp != NULL || sources->smbios_entry_32 != NULL ||
         sources->smbios_entry_64 != NULL) &&
        sources->memory_region_count == 0U) {
        return DAK_FIRMWARE_INVALID_ARGUMENT;
    }
    unsigned char *bytes = (unsigned char *)inventory;
    for (size_t i = 0U; i < sizeof(*inventory); ++i) bytes[i] = 0U;
    inventory->status = DAK_FIRMWARE_OK;
    inventory->acpi.status = parse_acpi(sources, &inventory->acpi);
    inventory->smbios.status = parse_smbios(sources, &inventory->smbios);
    if (inventory->acpi.status == DAK_FIRMWARE_NOT_PRESENT &&
        inventory->smbios.status == DAK_FIRMWARE_NOT_PRESENT) {
        inventory->status = DAK_FIRMWARE_NOT_PRESENT;
    }
    return inventory->status;
}

const char *dak_firmware_status_name(dak_firmware_status status) {
    switch (status) {
    case DAK_FIRMWARE_OK: return "ok";
    case DAK_FIRMWARE_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_FIRMWARE_NOT_PRESENT: return "not-present";
    case DAK_FIRMWARE_BAD_POINTER: return "bad-pointer";
    case DAK_FIRMWARE_OUT_OF_RANGE: return "out-of-range";
    case DAK_FIRMWARE_BAD_SIGNATURE: return "bad-signature";
    case DAK_FIRMWARE_BAD_CHECKSUM: return "bad-checksum";
    case DAK_FIRMWARE_BAD_LENGTH: return "bad-length";
    case DAK_FIRMWARE_MALFORMED: return "malformed";
    case DAK_FIRMWARE_LIMIT_REACHED: return "limit-reached";
    }
    return "unknown";
}
