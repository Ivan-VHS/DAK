#include "duck_acpi.h"

#define ACPI_RSDP_SCAN_STEP 16u
#define ACPI_SDT_MAX_BYTES UINT32_C(0x00100000)
#define ACPI_MCFG_FIXED_BYTES 44u

static uint8_t checksum8(const uint8_t *bytes, size_t length)
{
    uint8_t sum = 0u;
    size_t index;
    for (index = 0u; index < length; ++index) sum = (uint8_t)(sum + bytes[index]);
    return sum;
}

static uint32_t read_le32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8u) |
        ((uint32_t)bytes[2] << 16u) | ((uint32_t)bytes[3] << 24u);
}

static uint64_t read_le64(const uint8_t *bytes)
{
    return (uint64_t)read_le32(bytes) | ((uint64_t)read_le32(bytes + 4u) << 32u);
}

static int add_u64(uint64_t left, uint64_t right, uint64_t *out)
{
    if (out == NULL || left > UINT64_MAX - right) return 0;
    *out = left + right;
    return 1;
}

static int signature_is(const uint8_t *bytes, const char signature[4])
{
    return bytes[0] == (uint8_t)signature[0] &&
        bytes[1] == (uint8_t)signature[1] &&
        bytes[2] == (uint8_t)signature[2] &&
        bytes[3] == (uint8_t)signature[3];
}

static duck_acpi_status read_sdt_header(
    const duck_acpi_reader *reader,
    uint64_t address,
    uint8_t header[DUCK_ACPI_HEADER_BYTES],
    uint32_t *length
)
{
    uint64_t header_end;
    if (address == 0u || header == NULL || length == NULL ||
        !add_u64(address, DUCK_ACPI_HEADER_BYTES, &header_end))
        return DUCK_ACPI_INVALID_ARGUMENT;
    (void)header_end;
    if (!reader->read(reader->context, address, header, DUCK_ACPI_HEADER_BYTES))
        return DUCK_ACPI_IO_ERROR;
    *length = read_le32(header + 4u);
    if (*length < DUCK_ACPI_HEADER_BYTES || *length > ACPI_SDT_MAX_BYTES)
        return DUCK_ACPI_INVALID_TABLE;
    return DUCK_ACPI_OK;
}

static duck_acpi_status checksum_physical(
    const duck_acpi_reader *reader, uint64_t address, size_t length
)
{
    uint8_t scratch[128];
    uint8_t sum = 0u;
    size_t offset = 0u;
    if (reader == NULL || reader->read == NULL || address > UINT64_MAX - (uint64_t)length)
        return DUCK_ACPI_INVALID_ARGUMENT;
    while (offset < length) {
        const size_t chunk = length - offset < sizeof(scratch)
            ? length - offset : sizeof(scratch);
        size_t index;
        if (!reader->read(reader->context, address + (uint64_t)offset, scratch, chunk))
            return DUCK_ACPI_IO_ERROR;
        for (index = 0u; index < chunk; ++index) sum = (uint8_t)(sum + scratch[index]);
        offset += chunk;
    }
    return sum == 0u ? DUCK_ACPI_OK : DUCK_ACPI_CHECKSUM_ERROR;
}

static duck_acpi_status validate_root_table(
    const duck_acpi_reader *reader,
    uint64_t address,
    int is_xsdt,
    uint32_t *table_length
)
{
    uint8_t header[DUCK_ACPI_HEADER_BYTES];
    size_t entry_width = is_xsdt ? 8u : 4u;
    size_t count;
    duck_acpi_status status = read_sdt_header(reader, address, header, table_length);
    if (status != DUCK_ACPI_OK) return status;
    if ((is_xsdt && !signature_is(header, "XSDT")) ||
        (!is_xsdt && !signature_is(header, "RSDT"))) return DUCK_ACPI_INVALID_TABLE;
    if (((size_t)*table_length - DUCK_ACPI_HEADER_BYTES) % entry_width != 0u)
        return DUCK_ACPI_INVALID_TABLE;
    status = checksum_physical(reader, address, (size_t)*table_length);
    if (status != DUCK_ACPI_OK) return status;
    count = ((size_t)*table_length - DUCK_ACPI_HEADER_BYTES) / entry_width;
    if (count > DUCK_ACPI_MAX_ROOT_ENTRIES) return DUCK_ACPI_CAPACITY_EXHAUSTED;
    return DUCK_ACPI_OK;
}
duck_acpi_status duck_acpi_find_rsdp(
    const duck_acpi_reader *reader,
    uint64_t physical_start,
    size_t length,
    uint64_t *rsdp_physical_address,
    duck_acpi_rsdp *out
)
{
    uint8_t bytes[DUCK_ACPI_RSDP_V2_MIN_BYTES];
    uint64_t end;
    uint64_t address;
    if (reader == NULL || reader->read == NULL || rsdp_physical_address == NULL || out == NULL)
        return DUCK_ACPI_INVALID_ARGUMENT;
    *rsdp_physical_address = 0u;
    if (length < DUCK_ACPI_RSDP_V1_BYTES || !add_u64(physical_start, (uint64_t)length, &end))
        return DUCK_ACPI_INVALID_ARGUMENT;

    address = (physical_start + (ACPI_RSDP_SCAN_STEP - 1u)) & ~(uint64_t)(ACPI_RSDP_SCAN_STEP - 1u);
    if (address < physical_start) return DUCK_ACPI_INVALID_ARGUMENT;
    while (address <= end && end - address >= DUCK_ACPI_RSDP_V1_BYTES) {
        uint32_t rsdp_length = DUCK_ACPI_RSDP_V1_BYTES;
        if (!reader->read(reader->context, address, bytes, DUCK_ACPI_RSDP_V1_BYTES))
            return DUCK_ACPI_IO_ERROR;
        if (signature_is(bytes, "RSD PTR ") && checksum8(bytes, DUCK_ACPI_RSDP_V1_BYTES) == 0u) {
            if (bytes[15] >= 2u) {
                if (end - address < DUCK_ACPI_RSDP_V2_MIN_BYTES)
                    return DUCK_ACPI_INVALID_RSDP;
                if (!reader->read(reader->context, address, bytes, DUCK_ACPI_RSDP_V2_MIN_BYTES))
                    return DUCK_ACPI_IO_ERROR;
                rsdp_length = read_le32(bytes + 20u);
                if (rsdp_length < DUCK_ACPI_RSDP_V2_MIN_BYTES ||
                    rsdp_length > 4096u || (uint64_t)rsdp_length > end - address)
                    return DUCK_ACPI_INVALID_RSDP;
                {
                    uint8_t full[DUCK_ACPI_RSDP_V2_MIN_BYTES];
                    uint8_t checksum = 0u;
                    size_t offset;
                    if (!reader->read(reader->context, address, full, sizeof(full)))
                        return DUCK_ACPI_IO_ERROR;
                    checksum = checksum8(full, sizeof(full));
                    if (checksum != 0u) return DUCK_ACPI_CHECKSUM_ERROR;
                    /* Version-2 extended checksum is streamed to keep early stack usage bounded. */
                    {
                        uint8_t scratch[128];
                        size_t consumed = 0u;
                        uint8_t sum = 0u;
                        while (consumed < rsdp_length) {
                            const size_t chunk = rsdp_length - consumed < sizeof(scratch)
                                ? rsdp_length - consumed : sizeof(scratch);
                            if (!reader->read(reader->context, address + (uint64_t)consumed, scratch, chunk))
                                return DUCK_ACPI_IO_ERROR;
                            for (offset = 0u; offset < chunk; ++offset)
                                sum = (uint8_t)(sum + scratch[offset]);
                            consumed += chunk;
                        }
                        if (sum != 0u) return DUCK_ACPI_CHECKSUM_ERROR;
                    }
                }
            }
            out->revision = bytes[15];
            out->rsdt_address = read_le32(bytes + 16u);
            out->xsdt_address = out->revision >= 2u ? read_le64(bytes + 24u) : 0u;
            out->length = rsdp_length;
            *rsdp_physical_address = address;
            return DUCK_ACPI_OK;
        }
        if (address > UINT64_MAX - ACPI_RSDP_SCAN_STEP) break;
        address += ACPI_RSDP_SCAN_STEP;
    }
    return DUCK_ACPI_NOT_FOUND;
}

duck_acpi_status duck_acpi_read_mcfg(
    const duck_acpi_reader *reader,
    uint64_t rsdp_physical_address,
    void *table_buffer,
    size_t table_capacity,
    size_t *table_length
)
{
    uint8_t rsdp[DUCK_ACPI_RSDP_V2_MIN_BYTES];
    duck_acpi_rsdp parsed;
    uint64_t root_address;
    uint32_t root_length;
    int is_xsdt;
    size_t width, index, count;
    duck_acpi_status status;
    if (table_length != NULL) *table_length = 0u;
    if (reader == NULL || reader->read == NULL || rsdp_physical_address == 0u ||
        table_buffer == NULL || table_length == NULL || table_capacity < ACPI_MCFG_FIXED_BYTES)
        return DUCK_ACPI_INVALID_ARGUMENT;
    if (rsdp_physical_address > UINT64_MAX - DUCK_ACPI_RSDP_V1_BYTES)
        return DUCK_ACPI_INVALID_ARGUMENT;
    if (!reader->read(reader->context, rsdp_physical_address, rsdp, DUCK_ACPI_RSDP_V1_BYTES))
        return DUCK_ACPI_IO_ERROR;
    if (!signature_is(rsdp, "RSD PTR ") ||
        checksum8(rsdp, DUCK_ACPI_RSDP_V1_BYTES) != 0u) return DUCK_ACPI_INVALID_RSDP;
    parsed.revision = rsdp[15];
    parsed.rsdt_address = read_le32(rsdp + 16u);
    parsed.xsdt_address = 0u;
    parsed.length = DUCK_ACPI_RSDP_V1_BYTES;
    root_address = parsed.rsdt_address;
    is_xsdt = 0;
    if (parsed.revision >= 2u) {
        if (rsdp_physical_address > UINT64_MAX - DUCK_ACPI_RSDP_V2_MIN_BYTES)
            return DUCK_ACPI_INVALID_ARGUMENT;
        if (!reader->read(reader->context, rsdp_physical_address, rsdp, DUCK_ACPI_RSDP_V2_MIN_BYTES))
            return DUCK_ACPI_IO_ERROR;
        parsed.length = read_le32(rsdp + 20u);
        if (parsed.length < DUCK_ACPI_RSDP_V2_MIN_BYTES || parsed.length > 4096u ||
            rsdp_physical_address > UINT64_MAX - (uint64_t)parsed.length)
            return DUCK_ACPI_INVALID_RSDP;
        {
            uint8_t scratch[128];
            size_t consumed = 0u;
            uint8_t sum = 0u;
            while (consumed < parsed.length) {
                const size_t chunk = parsed.length - consumed < sizeof(scratch)
                    ? parsed.length - consumed : sizeof(scratch);
                size_t byte_index;
                if (!reader->read(reader->context, rsdp_physical_address + (uint64_t)consumed, scratch, chunk))
                    return DUCK_ACPI_IO_ERROR;
                for (byte_index = 0u; byte_index < chunk; ++byte_index)
                    sum = (uint8_t)(sum + scratch[byte_index]);
                consumed += chunk;
            }
            if (sum != 0u) return DUCK_ACPI_CHECKSUM_ERROR;
        }
        parsed.xsdt_address = read_le64(rsdp + 24u);
        if (parsed.xsdt_address != 0u) {
            root_address = parsed.xsdt_address;
            is_xsdt = 1;
        }
    }
    if (root_address == 0u) return DUCK_ACPI_INVALID_RSDP;
    status = validate_root_table(reader, root_address, is_xsdt, &root_length);
    if (status != DUCK_ACPI_OK) return status;
    width = is_xsdt ? 8u : 4u;
    count = ((size_t)root_length - DUCK_ACPI_HEADER_BYTES) / width;
    for (index = 0u; index < count; ++index) {
        uint8_t entry[8];
        uint64_t address;
        uint64_t entry_address;
        const uint64_t entry_offset = (uint64_t)DUCK_ACPI_HEADER_BYTES +
            (uint64_t)(index * width);
        if (!add_u64(root_address, entry_offset, &entry_address))
            return DUCK_ACPI_INVALID_TABLE;
        if (!reader->read(reader->context, entry_address, entry, width))
            return DUCK_ACPI_IO_ERROR;
        address = is_xsdt ? read_le64(entry) : (uint64_t)read_le32(entry);
        uint8_t header[DUCK_ACPI_HEADER_BYTES];
        uint32_t length;
        if (address == 0u) continue;
        status = read_sdt_header(reader, address, header, &length);
        if (status != DUCK_ACPI_OK) return status;
        if (!signature_is(header, "MCFG")) continue;
        if ((size_t)length > table_capacity) return DUCK_ACPI_CAPACITY_EXHAUSTED;
        if (address > UINT64_MAX - (uint64_t)length) return DUCK_ACPI_INVALID_TABLE;
        if (!reader->read(reader->context, address, table_buffer, (size_t)length))
            return DUCK_ACPI_IO_ERROR;
        if (checksum8((const uint8_t *)table_buffer, (size_t)length) != 0u)
            return DUCK_ACPI_CHECKSUM_ERROR;
        if (length < ACPI_MCFG_FIXED_BYTES ||
            ((size_t)length - ACPI_MCFG_FIXED_BYTES) % 16u != 0u)
            return DUCK_ACPI_INVALID_TABLE;
        *table_length = (size_t)length;
        return DUCK_ACPI_OK;
    }
    return DUCK_ACPI_MCFG_NOT_FOUND;
}

const char *duck_acpi_status_name(duck_acpi_status status)
{
    switch (status) {
    case DUCK_ACPI_OK: return "ok";
    case DUCK_ACPI_INVALID_ARGUMENT: return "invalid argument";
    case DUCK_ACPI_NOT_FOUND: return "RSDP not found";
    case DUCK_ACPI_IO_ERROR: return "physical read failed";
    case DUCK_ACPI_INVALID_RSDP: return "invalid RSDP";
    case DUCK_ACPI_INVALID_TABLE: return "invalid ACPI table";
    case DUCK_ACPI_CHECKSUM_ERROR: return "ACPI checksum mismatch";
    case DUCK_ACPI_CAPACITY_EXHAUSTED: return "ACPI output capacity exhausted";
    case DUCK_ACPI_MCFG_NOT_FOUND: return "ACPI MCFG not found";
    default: return "unknown ACPI status";
    }
}
