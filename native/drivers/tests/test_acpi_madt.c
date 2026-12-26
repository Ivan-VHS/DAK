#include "dak/platform/acpi_madt.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

typedef struct table_builder {
    uint8_t bytes[512];
    size_t length;
} table_builder;

static void write_le32(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8u);
    bytes[2] = (uint8_t)(value >> 16u);
    bytes[3] = (uint8_t)(value >> 24u);
}

static void write_le64(uint8_t *bytes, uint64_t value)
{
    write_le32(bytes, (uint32_t)value);
    write_le32(bytes + 4u, (uint32_t)(value >> 32u));
}

static void builder_init(table_builder *builder)
{
    memset(builder, 0, sizeof(*builder));
    memcpy(builder->bytes, "APIC", 4u);
    builder->bytes[8] = 5u;
    write_le32(builder->bytes + 36u, UINT32_C(0xfee00000));
    write_le32(builder->bytes + 40u, 1u);
    builder->length = 44u;
}

static uint8_t *append_entry(table_builder *builder, uint8_t type, uint8_t length)
{
    uint8_t *entry = builder->bytes + builder->length;
    memset(entry, 0, length);
    entry[0] = type;
    entry[1] = length;
    builder->length += length;
    return entry;
}

static void builder_finish(table_builder *builder)
{
    uint8_t checksum = 0u;
    write_le32(builder->bytes + 4u, (uint32_t)builder->length);
    builder->bytes[9] = 0u;
    for (size_t i = 0u; i < builder->length; ++i) {
        checksum = (uint8_t)(checksum + builder->bytes[i]);
    }
    builder->bytes[9] = (uint8_t)(0u - checksum);
}

static void append_valid_topology(table_builder *builder)
{
    uint8_t *entry;

    entry = append_entry(builder, 0u, 8u);
    entry[2] = 0u;
    entry[3] = 2u;
    write_le32(entry + 4u, 1u);

    entry = append_entry(builder, 9u, 16u);
    write_le32(entry + 4u, 300u);
    write_le32(entry + 8u, 1u);
    write_le32(entry + 12u, 1u);

    entry = append_entry(builder, 1u, 12u);
    entry[2] = 1u;
    write_le32(entry + 4u, UINT32_C(0xfec00000));
    write_le32(entry + 8u, 0u);

    entry = append_entry(builder, 2u, 10u);
    entry[2] = 0u;
    entry[3] = 0u;
    write_le32(entry + 4u, 2u);
    entry[8] = 0u;

    entry = append_entry(builder, 3u, 8u);
    write_le32(entry + 4u, 4u);

    entry = append_entry(builder, 4u, 6u);
    entry[4] = 0xffu;
    entry[5] = 1u;

    entry = append_entry(builder, 5u, 12u);
    write_le64(entry + 4u, UINT64_C(0x00000001fee00000));

    entry = append_entry(builder, 10u, 12u);
    write_le32(entry + 4u, UINT32_MAX);
    entry[8] = 1u;

    entry = append_entry(builder, 0x7fu, 4u); /* Unknown but length-valid entry. */
    entry[2] = 0x11u;
}

static int test_madt_parses_processor_ioapic_and_nmi_records(void)
{
    table_builder builder;
    dak_acpi_madt_v1 madt;

    builder_init(&builder);
    append_valid_topology(&builder);
    builder_finish(&builder);

    CHECK(dak_acpi_madt_parse(builder.bytes, builder.length, &madt) == DAK_ACPI_OK);
    CHECK(madt.version == DAK_ACPI_MADT_ABI);
    CHECK(madt.table_revision == 5u);
    CHECK(madt.madt_flags == 1u);
    CHECK(madt.local_apic_address == UINT64_C(0x00000001fee00000));
    CHECK(madt.processor_count == 2u);
    CHECK(madt.processors[0].processor_uid == 0u);
    CHECK(madt.processors[0].apic_id == 2u);
    CHECK(madt.processors[0].flags == 1u);
    CHECK(!madt.processors[0].x2apic);
    CHECK(madt.processors[1].processor_uid == 1u);
    CHECK(madt.processors[1].apic_id == 300u);
    CHECK(madt.processors[1].x2apic);
    CHECK(madt.io_apic_count == 1u);
    CHECK(madt.io_apics[0].id == 1u);
    CHECK(madt.io_apics[0].physical_address == UINT32_C(0xfec00000));
    CHECK(madt.override_count == 1u);
    CHECK(madt.overrides[0].source_irq == 0u);
    CHECK(madt.overrides[0].global_system_interrupt == 2u);
    CHECK(madt.nmi_source_count == 1u);
    CHECK(madt.nmi_sources[0].global_system_interrupt == 4u);
    CHECK(madt.local_nmi_count == 2u);
    CHECK(madt.local_nmis[0].processor_uid == 0xffu);
    CHECK(!madt.local_nmis[0].x2apic);
    CHECK(madt.local_nmis[1].processor_uid == UINT32_MAX);
    CHECK(madt.local_nmis[1].x2apic);
    return 1;
}

static int test_checksum_signature_and_buffer_length_fail_closed(void)
{
    table_builder builder;
    dak_acpi_madt_v1 madt;

    builder_init(&builder);
    append_valid_topology(&builder);
    builder_finish(&builder);
    builder.bytes[50] ^= 0x1u;
    CHECK(dak_acpi_madt_parse(builder.bytes, builder.length, &madt) ==
          DAK_ACPI_BAD_CHECKSUM);

    builder_init(&builder);
    append_valid_topology(&builder);
    builder_finish(&builder);
    builder.bytes[0] = 'X';
    CHECK(dak_acpi_madt_parse(builder.bytes, builder.length, &madt) ==
          DAK_ACPI_INVALID_SIGNATURE);

    builder_init(&builder);
    append_valid_topology(&builder);
    builder_finish(&builder);
    CHECK(dak_acpi_madt_parse(builder.bytes, builder.length - 1u, &madt) ==
          DAK_ACPI_INVALID_LENGTH);
    return 1;
}

static int test_malformed_entry_lengths_and_reserved_flags(void)
{
    table_builder builder;
    dak_acpi_madt_v1 madt;
    uint8_t *entry;

    builder_init(&builder);
    entry = append_entry(&builder, 0u, 1u);
    (void)entry;
    builder_finish(&builder);
    CHECK(dak_acpi_madt_parse(builder.bytes, builder.length, &madt) ==
          DAK_ACPI_MALFORMED_ENTRY);

    builder_init(&builder);
    entry = append_entry(&builder, 0u, 8u);
    entry[2] = 0u;
    entry[3] = 1u;
    write_le32(entry + 4u, 4u);
    builder.bytes[entry - builder.bytes + 1u] = 32u; /* length exceeds table */
    builder_finish(&builder);
    CHECK(dak_acpi_madt_parse(builder.bytes, builder.length, &madt) ==
          DAK_ACPI_MALFORMED_ENTRY);

    builder_init(&builder);
    write_le32(builder.bytes + 40u, 2u); /* reserved MADT flags */
    append_valid_topology(&builder);
    builder_finish(&builder);
    CHECK(dak_acpi_madt_parse(builder.bytes, builder.length, &madt) ==
          DAK_ACPI_UNSUPPORTED_FLAGS);
    return 1;
}

static int test_duplicate_apic_identity_is_rejected(void)
{
    table_builder builder;
    dak_acpi_madt_v1 madt;
    uint8_t *entry;

    builder_init(&builder);
    entry = append_entry(&builder, 0u, 8u);
    entry[2] = 0u;
    entry[3] = 2u;
    write_le32(entry + 4u, 1u);
    entry = append_entry(&builder, 9u, 16u);
    write_le32(entry + 4u, 2u); /* duplicate APIC ID */
    write_le32(entry + 8u, 1u);
    write_le32(entry + 12u, 1u);
    builder_finish(&builder);
    CHECK(dak_acpi_madt_parse(builder.bytes, builder.length, &madt) ==
          DAK_ACPI_INVALID_TOPOLOGY);
    return 1;
}

int main(void)
{
    if (!test_madt_parses_processor_ioapic_and_nmi_records() ||
        !test_checksum_signature_and_buffer_length_fail_closed() ||
        !test_malformed_entry_lengths_and_reserved_flags() ||
        !test_duplicate_apic_identity_is_rejected()) {
        return 1;
    }
    (void)puts("Duck ACPI MADT parser tests passed");
    return 0;
}
