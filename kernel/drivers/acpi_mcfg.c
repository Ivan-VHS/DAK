#include "acpi_mcfg.h"

#define ACPI_RSDP_V1_SIZE 20u
#define ACPI_RSDP_V2_MIN_SIZE 36u
#define ACPI_SDT_HEADER_SIZE 36u
#define ACPI_MCFG_HEADER_SIZE 44u
#define ACPI_MCFG_ALLOCATION_SIZE 16u

static uint32_t read_u32(const uint8_t *bytes) {
    return (uint32_t)bytes[0] |
        ((uint32_t)bytes[1] << 8u) |
        ((uint32_t)bytes[2] << 16u) |
        ((uint32_t)bytes[3] << 24u);
}

static uint64_t read_u64(const uint8_t *bytes) {
    return (uint64_t)read_u32(bytes) |
        ((uint64_t)read_u32(bytes + 4u) << 32u);
}

static uint16_t read_u16(const uint8_t *bytes) {
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static int checksum_valid(const uint8_t *bytes, size_t length) {
    uint8_t sum = 0u;
    size_t index;
    if (bytes == NULL || length == 0u) return 0;
    for (index = 0u; index < length; ++index) {
        sum = (uint8_t)(sum + bytes[index]);
    }
    return sum == 0u;
}

static int signature_equals(const uint8_t *bytes, const char signature[4]) {
    return bytes != NULL &&
        bytes[0] == (uint8_t)signature[0] &&
        bytes[1] == (uint8_t)signature[1] &&
        bytes[2] == (uint8_t)signature[2] &&
        bytes[3] == (uint8_t)signature[3];
}

static const uint8_t *map_table(
    const dak_acpi_map_ops *ops,
    uint64_t physical_address,
    uint32_t *out_length
) {
    const uint8_t *header;
    const uint8_t *full;
    uint32_t length;

    if (ops == NULL || ops->map == NULL || out_length == NULL ||
        physical_address == 0u) return NULL;
    header = ops->map(ops->context, physical_address, ACPI_SDT_HEADER_SIZE);
    if (header == NULL) return NULL;
    length = read_u32(header + 4u);
    if (length < ACPI_SDT_HEADER_SIZE ||
        length > DAK_ACPI_TABLE_MAX_LENGTH) return NULL;
    full = ops->map(ops->context, physical_address, length);
    if (full == NULL || !checksum_valid(full, length)) return NULL;
    *out_length = length;
    return full;
}

static dak_acpi_mcfg_status parse_mcfg(
    const uint8_t *table,
    uint32_t table_length,
    dak_pci_ecam_allocation *allocations,
    size_t capacity,
    size_t *out_count
) {
    uint32_t payload_length;
    uint32_t entries;
    uint32_t index;
    size_t count = 0u;

    if (table == NULL || table_length < ACPI_MCFG_HEADER_SIZE ||
        !signature_equals(table, "MCFG")) {
        return DAK_ACPI_MCFG_BAD_MCFG;
    }
    payload_length = table_length - ACPI_MCFG_HEADER_SIZE;
    if (payload_length % ACPI_MCFG_ALLOCATION_SIZE != 0u) {
        return DAK_ACPI_MCFG_BAD_MCFG;
    }
    entries = payload_length / ACPI_MCFG_ALLOCATION_SIZE;

    for (index = 0u; index < entries; ++index) {
        const uint8_t *entry = table + ACPI_MCFG_HEADER_SIZE +
            (size_t)index * ACPI_MCFG_ALLOCATION_SIZE;
        dak_pci_ecam_allocation candidate;
        uint64_t bus_count;
        uint64_t span;
        uint64_t last_offset;

        candidate.base = read_u64(entry);
        candidate.segment = read_u16(entry + 8u);
        candidate.start_bus = entry[10];
        candidate.end_bus = entry[11];

        if (read_u32(entry + 12u) != 0u ||
            candidate.base == 0u ||
            (candidate.base & UINT64_C(0xfffff)) != 0u ||
            candidate.start_bus > candidate.end_bus) {
            return DAK_ACPI_MCFG_BAD_MCFG;
        }

        bus_count = (uint64_t)candidate.end_bus -
            (uint64_t)candidate.start_bus + 1u;
        span = bus_count << 20u;
        last_offset = (uint64_t)candidate.end_bus << 20u;
        if (candidate.base > UINT64_MAX - last_offset ||
            candidate.base + last_offset > UINT64_MAX - UINT64_C(0x100000)) {
            return DAK_ACPI_MCFG_BAD_MCFG;
        }
        if (span == 0u) return DAK_ACPI_MCFG_BAD_MCFG;
        for (size_t previous = 0u; previous < count; ++previous) {
            const dak_pci_ecam_allocation *registered = &allocations[previous];
            if (registered->segment == candidate.segment &&
                !(candidate.end_bus < registered->start_bus ||
                  candidate.start_bus > registered->end_bus)) {
                return DAK_ACPI_MCFG_BAD_MCFG;
            }
        }

        if (count == capacity) {
            *out_count = count;
            return DAK_ACPI_MCFG_CAPACITY;
        }
        allocations[count++] = candidate;
    }

    *out_count = count;
    return count != 0u ? DAK_ACPI_MCFG_OK : DAK_ACPI_MCFG_NOT_FOUND;
}

dak_acpi_mcfg_status dak_acpi_mcfg_discover(
    const void *rsdp_pointer,
    const dak_acpi_map_ops *map_ops,
    dak_pci_ecam_allocation *allocations,
    size_t capacity,
    size_t *out_count
) {
    const uint8_t *rsdp = (const uint8_t *)rsdp_pointer;
    const uint8_t *root;
    const uint8_t *mcfg;
    uint64_t root_address;
    uint32_t rsdp_length;
    uint32_t root_length;
    uint32_t entry_size;
    uint32_t index;

    if (rsdp == NULL || map_ops == NULL || map_ops->map == NULL ||
        allocations == NULL || capacity == 0u || out_count == NULL) {
        return DAK_ACPI_MCFG_INVALID_ARGUMENT;
    }
    *out_count = 0u;

    if (!signature_equals(rsdp, "RSD PTR ") ||
        !checksum_valid(rsdp, ACPI_RSDP_V1_SIZE)) {
        return DAK_ACPI_MCFG_BAD_RSDP;
    }

    if (rsdp[15] >= 2u) {
        rsdp_length = read_u32(rsdp + 20u);
        if (rsdp_length < ACPI_RSDP_V2_MIN_SIZE ||
            rsdp_length > 4096u ||
            !checksum_valid(rsdp, rsdp_length)) {
            return DAK_ACPI_MCFG_BAD_RSDP;
        }
        root_address = read_u64(rsdp + 24u);
        entry_size = 8u;
    } else {
        root_address = (uint64_t)read_u32(rsdp + 16u);
        entry_size = 4u;
    }

    root = map_table(map_ops, root_address, &root_length);
    if (root == NULL) return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
    if ((entry_size == 8u && !signature_equals(root, "XSDT")) ||
        (entry_size == 4u && !signature_equals(root, "RSDT")) ||
        root_length < ACPI_SDT_HEADER_SIZE ||
        (root_length - ACPI_SDT_HEADER_SIZE) % entry_size != 0u) {
        return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
    }

    for (index = 0u;
         index < (root_length - ACPI_SDT_HEADER_SIZE) / entry_size;
         ++index) {
        const uint8_t *entry = root + ACPI_SDT_HEADER_SIZE +
            (size_t)index * entry_size;
        const uint64_t table_address = entry_size == 8u
            ? read_u64(entry) : (uint64_t)read_u32(entry);
        uint32_t table_length = 0u;

        mcfg = map_table(map_ops, table_address, &table_length);
        if (mcfg == NULL) continue;
        if (!signature_equals(mcfg, "MCFG")) continue;
        return parse_mcfg(
            mcfg, table_length, allocations, capacity, out_count);
    }

    return DAK_ACPI_MCFG_NOT_FOUND;
}
