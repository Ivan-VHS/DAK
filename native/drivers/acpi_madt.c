#include "dak/platform/acpi_madt.h"

#include <string.h>

#define ACPI_MADT_MINIMUM_BYTES 44u
#define ACPI_MADT_HEADER_BYTES 36u
#define ACPI_MADT_ENTRY_START 44u
#define ACPI_MADT_PCAT_COMPAT UINT32_C(1)

static uint16_t read_le16(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static uint32_t read_le32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
        ((uint32_t)bytes[1] << 8u) |
        ((uint32_t)bytes[2] << 16u) |
        ((uint32_t)bytes[3] << 24u);
}

static uint64_t read_le64(const uint8_t *bytes)
{
    return (uint64_t)read_le32(bytes) |
        ((uint64_t)read_le32(bytes + 4u) << 32u);
}

static bool checksum_valid(const uint8_t *bytes, size_t length)
{
    uint8_t checksum = 0u;
    for (size_t i = 0u; i < length; ++i) {
        checksum = (uint8_t)(checksum + bytes[i]);
    }
    return checksum == 0u;
}

static bool interrupt_flags_valid(uint16_t flags)
{
    const uint16_t polarity = flags & 3u;
    const uint16_t trigger = (flags >> 2u) & 3u;
    if ((flags & UINT16_C(0xfff0)) != 0u) return false;
    if (polarity == 2u || trigger == 2u) return false;
    return true;
}

static bool processor_duplicate(
    const dak_acpi_madt_v1 *madt,
    uint32_t uid,
    uint32_t apic_id
)
{
    for (uint32_t i = 0u; i < madt->processor_count; ++i) {
        if (madt->processors[i].processor_uid == uid ||
            madt->processors[i].apic_id == apic_id) return true;
    }
    return false;
}

static dak_acpi_status append_processor(
    dak_acpi_madt_v1 *madt,
    uint32_t uid,
    uint32_t apic_id,
    uint32_t flags,
    bool x2apic,
    bool *local_apic_override_seen
)
{
    if ((flags & ~UINT32_C(3)) != 0u) return DAK_ACPI_UNSUPPORTED_FLAGS;
    if (processor_duplicate(madt, uid, apic_id)) return DAK_ACPI_INVALID_TOPOLOGY;
    if (madt->processor_count >= DAK_ACPI_MADT_MAX_PROCESSORS) {
        return DAK_ACPI_CAPACITY;
    }
    madt->processors[madt->processor_count].processor_uid = uid;
    madt->processors[madt->processor_count].apic_id = apic_id;
    madt->processors[madt->processor_count].flags = flags;
    madt->processors[madt->processor_count].x2apic = x2apic;
    ++madt->processor_count;
    return DAK_ACPI_OK;
}

static dak_acpi_status parse_entry(
    dak_acpi_madt_v1 *madt,
    const uint8_t *entry,
    uint8_t type,
    uint8_t length
)
{
    switch (type) {
        case 0u: /* Processor Local APIC */
            if (length < 8u) return DAK_ACPI_MALFORMED_ENTRY;
            return append_processor(madt, entry[2], entry[3],
                                    read_le32(entry + 4u), false);

        case 1u: { /* I/O APIC */
            dak_acpi_io_apic *io_apic;
            uint8_t id;
            uint32_t address;
            uint32_t gsi_base;
            if (length < 12u) return DAK_ACPI_MALFORMED_ENTRY;
            id = entry[2];
            address = read_le32(entry + 4u);
            gsi_base = read_le32(entry + 8u);
            if (entry[3] != 0u || address == 0u ||
                (address & UINT32_C(0xfff)) != 0u) {
                return DAK_ACPI_MALFORMED_ENTRY;
            }
            for (uint32_t i = 0u; i < madt->io_apic_count; ++i) {
                if (madt->io_apics[i].id == id ||
                    madt->io_apics[i].global_system_interrupt_base == gsi_base) {
                    return DAK_ACPI_INVALID_TOPOLOGY;
                }
            }
            if (madt->io_apic_count >= DAK_ACPI_MADT_MAX_IO_APICS) {
                return DAK_ACPI_CAPACITY;
            }
            io_apic = &madt->io_apics[madt->io_apic_count++];
            io_apic->id = id;
            io_apic->physical_address = address;
            io_apic->global_system_interrupt_base = gsi_base;
            return DAK_ACPI_OK;
        }

        case 2u: { /* Interrupt Source Override */
            dak_acpi_interrupt_override *override;
            uint16_t flags;
            if (length < 10u) return DAK_ACPI_MALFORMED_ENTRY;
            flags = read_le16(entry + 8u);
            if (!interrupt_flags_valid(flags)) {
                return DAK_ACPI_UNSUPPORTED_FLAGS;
            }
            for (uint32_t i = 0u; i < madt->override_count; ++i) {
                if (madt->overrides[i].bus == entry[2] &&
                    madt->overrides[i].source_irq == entry[3]) {
                    return DAK_ACPI_INVALID_TOPOLOGY;
                }
            }
            if (madt->override_count >= DAK_ACPI_MADT_MAX_ISO) {
                return DAK_ACPI_CAPACITY;
            }
            override = &madt->overrides[madt->override_count++];
            override->bus = entry[2];
            override->source_irq = entry[3];
            override->global_system_interrupt = read_le32(entry + 4u);
            override->flags = flags;
            return DAK_ACPI_OK;
        }

        case 3u: { /* NMI Source */
            dak_acpi_nmi_source *nmi;
            uint16_t flags;
            uint32_t gsi;
            if (length < 8u) return DAK_ACPI_MALFORMED_ENTRY;
            flags = read_le16(entry + 2u);
            gsi = read_le32(entry + 4u);
            if (!interrupt_flags_valid(flags)) return DAK_ACPI_UNSUPPORTED_FLAGS;
            for (uint32_t i = 0u; i < madt->nmi_source_count; ++i) {
                if (madt->nmi_sources[i].global_system_interrupt == gsi) {
                    return DAK_ACPI_INVALID_TOPOLOGY;
                }
            }
            if (madt->nmi_source_count >= DAK_ACPI_MADT_MAX_NMI) {
                return DAK_ACPI_CAPACITY;
            }
            nmi = &madt->nmi_sources[madt->nmi_source_count++];
            nmi->flags = flags;
            nmi->global_system_interrupt = gsi;
            return DAK_ACPI_OK;
        }

        case 4u: { /* Local APIC NMI */
            dak_acpi_local_apic_nmi *nmi;
            uint16_t flags;
            uint32_t uid;
            uint8_t lint;
            if (length < 6u) return DAK_ACPI_MALFORMED_ENTRY;
            flags = read_le16(entry + 2u);
            uid = entry[4];
            lint = entry[5];
            if (!interrupt_flags_valid(flags) || lint > 1u) {
                return DAK_ACPI_UNSUPPORTED_FLAGS;
            }
            if (madt->local_nmi_count >= DAK_ACPI_MADT_MAX_NMI) {
                return DAK_ACPI_CAPACITY;
            }
            nmi = &madt->local_nmis[madt->local_nmi_count++];
            nmi->processor_uid = uid;
            nmi->flags = flags;
            nmi->lint = lint;
            nmi->x2apic = false;
            return DAK_ACPI_OK;
        }

        case 5u: /* Local APIC Address Override */
            if (length < 12u || entry[2] != 0u || entry[3] != 0u) {
                return DAK_ACPI_MALFORMED_ENTRY;
            }
            if (local_apic_override_seen == NULL || *local_apic_override_seen) {
                return DAK_ACPI_INVALID_TOPOLOGY;
            }
            madt->local_apic_address = read_le64(entry + 4u);
            if (madt->local_apic_address == 0u ||
                (madt->local_apic_address & UINT64_C(0xfff)) != 0u) {
                return DAK_ACPI_INVALID_TOPOLOGY;
            }
            *local_apic_override_seen = true;
            return DAK_ACPI_OK;

        case 9u: /* Processor Local x2APIC */
            if (length < 16u) return DAK_ACPI_MALFORMED_ENTRY;
            if (entry[2] != 0u || entry[3] != 0u) {
                return DAK_ACPI_MALFORMED_ENTRY;
            }
            return append_processor(madt, read_le32(entry + 12u),
                                    read_le32(entry + 4u),
                                    read_le32(entry + 8u), true);

        case 10u: { /* Local x2APIC NMI */
            dak_acpi_local_apic_nmi *nmi;
            uint16_t flags;
            uint32_t uid;
            uint8_t lint;
            if (length < 12u) return DAK_ACPI_MALFORMED_ENTRY;
            flags = read_le16(entry + 2u);
            uid = read_le32(entry + 4u);
            lint = entry[8];
            if (entry[9] != 0u ||
                entry[10] != 0u || entry[11] != 0u) {
                return DAK_ACPI_MALFORMED_ENTRY;
            }
            if (!interrupt_flags_valid(flags) || lint > 1u) {
                return DAK_ACPI_UNSUPPORTED_FLAGS;
            }
            if (madt->local_nmi_count >= DAK_ACPI_MADT_MAX_NMI) {
                return DAK_ACPI_CAPACITY;
            }
            nmi = &madt->local_nmis[madt->local_nmi_count++];
            nmi->processor_uid = uid;
            nmi->flags = flags;
            nmi->lint = lint;
            nmi->x2apic = true;
            return DAK_ACPI_OK;
        }

        default:
            return DAK_ACPI_OK; /* Unknown, length-checked entries are skipped. */
    }
}

dak_acpi_status dak_acpi_madt_parse(
    const uint8_t *table_bytes,
    size_t available_bytes,
    dak_acpi_madt_v1 *out_madt
)
{
    dak_acpi_madt_v1 candidate;
    uint32_t table_length;
    size_t offset;
    bool local_apic_override_seen = false;

    if (table_bytes == NULL || out_madt == NULL) return DAK_ACPI_INVALID_ARGUMENT;
    if (available_bytes < ACPI_MADT_MINIMUM_BYTES) return DAK_ACPI_INVALID_LENGTH;
    if (memcmp(table_bytes, "APIC", 4u) != 0) return DAK_ACPI_INVALID_SIGNATURE;
    table_length = read_le32(table_bytes + 4u);
    if (table_length < ACPI_MADT_MINIMUM_BYTES ||
        (size_t)table_length > available_bytes) return DAK_ACPI_INVALID_LENGTH;
    if (table_bytes[8] == 0u) return DAK_ACPI_INVALID_LENGTH;
    if (!checksum_valid(table_bytes, table_length)) return DAK_ACPI_BAD_CHECKSUM;

    (void)memset(&candidate, 0, sizeof(candidate));
    candidate.struct_size = (uint32_t)sizeof(candidate);
    candidate.version = DAK_ACPI_MADT_ABI;
    candidate.table_revision = table_bytes[8];
    candidate.local_apic_address = read_le32(table_bytes + ACPI_MADT_HEADER_BYTES);
    candidate.madt_flags = read_le32(table_bytes + ACPI_MADT_HEADER_BYTES + 4u);
    if ((candidate.madt_flags & ~ACPI_MADT_PCAT_COMPAT) != 0u) {
        return DAK_ACPI_UNSUPPORTED_FLAGS;
    }

    offset = ACPI_MADT_ENTRY_START;
    while (offset < (size_t)table_length) {
        const uint8_t *entry;
        uint8_t type;
        uint8_t length;
        dak_acpi_status status;
        if ((size_t)table_length - offset < 2u) return DAK_ACPI_MALFORMED_ENTRY;
        type = table_bytes[offset];
        length = table_bytes[offset + 1u];
        if (length < 2u || (size_t)length > (size_t)table_length - offset) {
            return DAK_ACPI_MALFORMED_ENTRY;
        }
        entry = table_bytes + offset;
        status = parse_entry(&candidate, entry, type, length,
                             &local_apic_override_seen);
        if (status != DAK_ACPI_OK) return status;
        offset += length;
    }

    if (candidate.local_apic_address == 0u ||
        (candidate.local_apic_address & UINT64_C(0xfff)) != 0u) {
        return DAK_ACPI_INVALID_TOPOLOGY;
    }
    {
        bool enabled_processor_found = false;
        for (uint32_t i = 0u; i < candidate.processor_count; ++i) {
            if ((candidate.processors[i].flags & 1u) != 0u) {
                enabled_processor_found = true;
                break;
            }
        }
        if (!enabled_processor_found) return DAK_ACPI_INVALID_TOPOLOGY;
    }

    *out_madt = candidate;
    return DAK_ACPI_OK;
}

const char *dak_acpi_status_name(dak_acpi_status status)
{
    switch (status) {
        case DAK_ACPI_OK: return "ok";
        case DAK_ACPI_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_ACPI_INVALID_SIGNATURE: return "invalid-signature";
        case DAK_ACPI_INVALID_LENGTH: return "invalid-length";
        case DAK_ACPI_BAD_CHECKSUM: return "bad-checksum";
        case DAK_ACPI_MALFORMED_ENTRY: return "malformed-entry";
        case DAK_ACPI_CAPACITY: return "capacity";
        case DAK_ACPI_INVALID_TOPOLOGY: return "invalid-topology";
        case DAK_ACPI_UNSUPPORTED_FLAGS: return "unsupported-flags";
        default: return "unknown";
    }
}
