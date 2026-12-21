#include "acpi_madt.h"

#define ACPI_RSDP_V1_SIZE 20u
#define ACPI_RSDP_V2_MIN_SIZE 36u
#define ACPI_SDT_HEADER_SIZE 36u
#define ACPI_MADT_FIXED_SIZE 44u
#define ACPI_TABLE_MAX_LENGTH (1024u * 1024u)

#define MADT_LOCAL_APIC 0u
#define MADT_IO_APIC 1u
#define MADT_INTERRUPT_OVERRIDE 2u
#define MADT_LOCAL_APIC_ADDRESS_OVERRIDE 5u
#define MADT_X2APIC 9u

static uint16_t read_le16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}
static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
        ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}
static uint64_t read_le64(const uint8_t *p) {
    return (uint64_t)read_le32(p) | ((uint64_t)read_le32(p + 4u) << 32u);
}
static int signature_is(const uint8_t *p, const char *signature) {
    for (size_t index = 0u; index < 4u; ++index) {
        if (p[index] != (uint8_t)signature[index]) return 0;
    }
    return 1;
}
static int checksum_valid(const uint8_t *p, size_t length) {
    uint8_t sum = 0u;
    for (size_t index = 0u; index < length; ++index) {
        sum = (uint8_t)(sum + p[index]);
    }
    return sum == 0u;
}
static const uint8_t *map_sdt(
    const dak_acpi_map_ops *ops, uint64_t physical, uint32_t *out_length
) {
    const uint8_t *header;
    const uint8_t *table;
    uint32_t length;
    if (physical == 0u || ops == NULL || ops->map == NULL ||
        out_length == NULL) return NULL;
    header = ops->map(ops->context, physical, ACPI_SDT_HEADER_SIZE);
    if (header == NULL) return NULL;
    length = read_le32(header + 4u);
    if (length < ACPI_SDT_HEADER_SIZE || length > ACPI_TABLE_MAX_LENGTH) {
        return NULL;
    }
    table = ops->map(ops->context, physical, length);
    if (table == NULL || !checksum_valid(table, length)) return NULL;
    *out_length = length;
    return table;
}

static dak_acpi_mcfg_status parse_madt(
    const uint8_t *table, uint32_t length, dak_acpi_madt_info *info
) {
    size_t offset = ACPI_MADT_FIXED_SIZE;
    if (table == NULL || !signature_is(table, "APIC") ||
        length < ACPI_MADT_FIXED_SIZE) return DAK_ACPI_MCFG_BAD_ROOT_TABLE;

    info->local_apic_address = read_le32(table + 36u);
    info->flags = read_le32(table + 40u);
    if (info->local_apic_address == 0u ||
        (info->local_apic_address & UINT64_C(0xfff)) != 0u) {
        return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
    }

    while (offset < length) {
        const uint8_t *entry;
        uint8_t type;
        uint8_t entry_length;
        if (length - offset < 2u) return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
        entry = table + offset;
        type = entry[0];
        entry_length = entry[1];
        if (entry_length < 2u || entry_length > length - offset) {
            return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
        }

        if (type == MADT_LOCAL_APIC) {
            if (entry_length < 8u) return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
            if ((read_le32(entry + 4u) & 3u) != 0u) {
                if (info->processor_count >= DAK_ACPI_MADT_MAX_PROCESSORS) {
                    return DAK_ACPI_MCFG_CAPACITY;
                }
                dak_acpi_madt_processor *processor =
                    &info->processors[info->processor_count++];
                processor->acpi_uid = entry[2];
                processor->apic_id = entry[3];
                processor->flags = read_le32(entry + 4u);
            }
        } else if (type == MADT_IO_APIC) {
            if (entry_length < 12u) return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
            if (info->ioapic_count >= DAK_ACPI_MADT_MAX_IOAPICS) {
                return DAK_ACPI_MCFG_CAPACITY;
            }
            dak_acpi_madt_ioapic *ioapic =
                &info->ioapics[info->ioapic_count++];
            ioapic->id = entry[2];
            ioapic->mmio_address = read_le32(entry + 4u);
            ioapic->global_irq_base = read_le32(entry + 8u);
            if (ioapic->mmio_address == 0u ||
                (ioapic->mmio_address & 0xfffu) != 0u) {
                return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
            }
        } else if (type == MADT_INTERRUPT_OVERRIDE) {
            if (entry_length < 10u) return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
            if (info->override_count >= DAK_ACPI_MADT_MAX_OVERRIDES) {
                return DAK_ACPI_MCFG_CAPACITY;
            }
            dak_acpi_madt_override *override =
                &info->overrides[info->override_count++];
            override->bus = entry[2];
            override->source_irq = entry[3];
            override->global_irq = read_le32(entry + 4u);
            override->flags = read_le16(entry + 8u);
        } else if (type == MADT_LOCAL_APIC_ADDRESS_OVERRIDE) {
            if (entry_length < 12u) return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
            info->local_apic_address = read_le64(entry + 4u);
            if (info->local_apic_address == 0u ||
                (info->local_apic_address & UINT64_C(0xfff)) != 0u) {
                return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
            }
        } else if (type == MADT_X2APIC) {
            if (entry_length < 16u) return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
            if ((read_le32(entry + 8u) & 3u) != 0u) {
                if (info->processor_count >= DAK_ACPI_MADT_MAX_PROCESSORS) {
                    return DAK_ACPI_MCFG_CAPACITY;
                }
                dak_acpi_madt_processor *processor =
                    &info->processors[info->processor_count++];
                processor->apic_id = read_le32(entry + 4u);
                processor->flags = read_le32(entry + 8u);
                processor->acpi_uid = read_le32(entry + 12u);
            }
        }
        offset += entry_length;
    }

    return DAK_ACPI_MCFG_OK;
}

dak_acpi_mcfg_status dak_acpi_madt_discover(
    const void *rsdp_pointer,
    const dak_acpi_map_ops *map_ops,
    dak_acpi_madt_info *info
) {
    const uint8_t *rsdp = (const uint8_t *)rsdp_pointer;
    const uint8_t *root;
    uint64_t root_address;
    uint32_t root_length;
    uint32_t entry_size;

    if (rsdp == NULL || map_ops == NULL || map_ops->map == NULL ||
        info == NULL) return DAK_ACPI_MCFG_INVALID_ARGUMENT;
    for (size_t index = 0u; index < sizeof(*info); ++index) {
        ((uint8_t *)info)[index] = 0u;
    }
    if (!signature_is(rsdp, "RSD ") || rsdp[4] != 'P' ||
        !checksum_valid(rsdp, ACPI_RSDP_V1_SIZE)) {
        return DAK_ACPI_MCFG_BAD_RSDP;
    }

    if (rsdp[15] >= 2u) {
        const uint32_t rsdp_length = read_le32(rsdp + 20u);
        if (rsdp_length < ACPI_RSDP_V2_MIN_SIZE ||
            rsdp_length > 4096u || !checksum_valid(rsdp, rsdp_length)) {
            return DAK_ACPI_MCFG_BAD_RSDP;
        }
        root_address = read_le64(rsdp + 24u);
        entry_size = 8u;
    } else {
        root_address = (uint64_t)read_le32(rsdp + 16u);
        entry_size = 4u;
    }

    root = map_sdt(map_ops, root_address, &root_length);
    if (root == NULL) return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
    if ((entry_size == 8u && !signature_is(root, "XSDT")) ||
        (entry_size == 4u && !signature_is(root, "RSDT")) ||
        root_length < ACPI_SDT_HEADER_SIZE ||
        (root_length - ACPI_SDT_HEADER_SIZE) % entry_size != 0u) {
        return DAK_ACPI_MCFG_BAD_ROOT_TABLE;
    }

    for (uint32_t index = 0u;
         index < (root_length - ACPI_SDT_HEADER_SIZE) / entry_size;
         ++index) {
        const uint8_t *entry = root + ACPI_SDT_HEADER_SIZE +
            (size_t)index * entry_size;
        const uint64_t address = entry_size == 8u
            ? read_le64(entry) : (uint64_t)read_le32(entry);
        uint32_t table_length = 0u;
        const uint8_t *table = map_sdt(map_ops, address, &table_length);
        if (table == NULL || !signature_is(table, "APIC")) continue;
        return parse_madt(table, table_length, info);
    }

    return DAK_ACPI_MCFG_NOT_FOUND;
}
