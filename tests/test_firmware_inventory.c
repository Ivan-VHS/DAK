#include "firmware_inventory.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

typedef struct smbios_fixture {
    uint8_t entry[24];
    uint8_t table[128];
    size_t table_length;
} smbios_fixture;

static void put_le32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
    p[2] = (uint8_t)(value >> 16u);
    p[3] = (uint8_t)(value >> 24u);
}
static void put_be32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24u);
    p[1] = (uint8_t)(value >> 16u);
    p[2] = (uint8_t)(value >> 8u);
    p[3] = (uint8_t)value;
}
static void checksum(uint8_t *p, size_t length, size_t offset) {
    uint8_t sum = 0u;
    p[offset] = 0u;
    for (size_t i = 0u; i < length; ++i) sum = (uint8_t)(sum + p[i]);
    p[offset] = (uint8_t)(0u - sum);
}
static const uint8_t *map_smbios(void *opaque, uint64_t physical, size_t length) {
    smbios_fixture *fixture = (smbios_fixture *)opaque;
    if (physical != UINT64_C(0x8000) || length > fixture->table_length) return NULL;
    return fixture->table;
}
static void smbios_fixture_init(smbios_fixture *fixture) {
    size_t offset = 0u;
    memset(fixture, 0, sizeof(*fixture));

    fixture->table[offset++] = 1u; /* System Information */
    fixture->table[offset++] = 8u;
    fixture->table[offset++] = 1u;
    fixture->table[offset++] = 0u;
    fixture->table[offset++] = 1u; /* Manufacturer string */
    fixture->table[offset++] = 2u; /* Product string */
    fixture->table[offset++] = 0u;
    fixture->table[offset++] = 3u; /* Serial string */
    memcpy(fixture->table + offset, "OpenAI\0DAK Test\0DAK-123\0\0", 26u);
    offset += 26u;

    fixture->table[offset++] = 4u; /* Processor Information */
    fixture->table[offset++] = 4u;
    fixture->table[offset++] = 2u;
    fixture->table[offset++] = 0u;
    fixture->table[offset++] = 0u;
    fixture->table[offset++] = 0u;

    fixture->table[offset++] = 17u; /* Memory Device */
    fixture->table[offset++] = 4u;
    fixture->table[offset++] = 3u;
    fixture->table[offset++] = 0u;
    fixture->table[offset++] = 0u;
    fixture->table[offset++] = 0u;

    fixture->table[offset++] = 127u; /* End-of-table */
    fixture->table[offset++] = 4u;
    fixture->table[offset++] = 0xffu;
    fixture->table[offset++] = 0xffu;
    fixture->table[offset++] = 0u;
    fixture->table[offset++] = 0u;
    fixture->table_length = offset;

    memcpy(fixture->entry, "_SM3_", 5u);
    fixture->entry[6] = 24u;
    fixture->entry[7] = 3u;
    fixture->entry[8] = 5u;
    put_le32(fixture->entry + 12u, (uint32_t)fixture->table_length);
    fixture->entry[16] = 0x00u;
    fixture->entry[17] = 0x80u;
    checksum(fixture->entry, 24u, 5u);
}

static int test_smbios3_inventory(void) {
    smbios_fixture fixture;
    dak_firmware_map_ops map;
    dak_smbios_summary summary;
    smbios_fixture_init(&fixture);
    map.context = &fixture;
    map.map = map_smbios;

    CHECK(dak_smbios_discover(fixture.entry, &map, &summary) == DAK_FIRMWARE_OK);
    CHECK(summary.major_version == 3u && summary.minor_version == 5u);
    CHECK(summary.processor_count == 1u);
    CHECK(summary.memory_device_count == 1u);
    CHECK(summary.structure_count == 4u);
    CHECK(strcmp(summary.system_manufacturer, "OpenAI") == 0);
    CHECK(strcmp(summary.product_name, "DAK Test") == 0);
    CHECK(strcmp(summary.serial_number, "DAK-123") == 0);

    fixture.entry[8] ^= 1u;
    CHECK(dak_smbios_discover(fixture.entry, &map, &summary) ==
          DAK_FIRMWARE_BAD_ENTRY_POINT);
    return 1;
}

typedef struct fdt_builder {
    uint8_t structure[512];
    size_t structure_length;
    uint8_t strings[128];
    size_t strings_length;
} fdt_builder;

static void fdt_token(fdt_builder *builder, uint32_t token) {
    put_be32(builder->structure + builder->structure_length, token);
    builder->structure_length += 4u;
}
static void fdt_bytes(fdt_builder *builder, const void *bytes, size_t length) {
    memcpy(builder->structure + builder->structure_length, bytes, length);
    builder->structure_length += length;
}
static void fdt_align(fdt_builder *builder) {
    while ((builder->structure_length & 3u) != 0u) {
        builder->structure[builder->structure_length++] = 0u;
    }
}
static uint32_t fdt_add_string(fdt_builder *builder, const char *value) {
    const uint32_t offset = (uint32_t)builder->strings_length;
    const size_t length = strlen(value) + 1u;
    memcpy(builder->strings + builder->strings_length, value, length);
    builder->strings_length += length;
    return offset;
}
static void fdt_property(fdt_builder *builder, uint32_t name_offset,
                         const void *value, size_t length) {
    fdt_token(builder, 3u);
    put_be32(builder->structure + builder->structure_length, (uint32_t)length);
    put_be32(builder->structure + builder->structure_length + 4u, name_offset);
    builder->structure_length += 8u;
    fdt_bytes(builder, value, length);
    fdt_align(builder);
}
static size_t make_fdt(uint8_t *blob, size_t capacity) {
    fdt_builder builder = {0};
    const uint32_t address_cells = fdt_add_string(&builder, "#address-cells");
    const uint32_t size_cells = fdt_add_string(&builder, "#size-cells");
    const uint32_t compatible = fdt_add_string(&builder, "compatible");
    const uint32_t reg = fdt_add_string(&builder, "reg");
    const uint32_t status = fdt_add_string(&builder, "status");
    const uint8_t empty_name[4] = {0, 0, 0, 0};
    const uint8_t two_cells[4] = {0, 0, 0, 2};
    const uint8_t one_cell[4] = {0, 0, 0, 1};
    const uint8_t compatible_value[] = "ns16550a";
    const uint8_t reg_value[12] = {
        0, 0, 0, 0, 0, 0, 0x10, 0, 0, 0, 1, 0
    };
    const uint8_t status_value[] = "okay";
    const char node_name[] = "uart@1000";
    size_t strings_offset;
    size_t total_size;

    fdt_token(&builder, 1u); /* root */
    fdt_bytes(&builder, empty_name, sizeof(empty_name));
    fdt_property(&builder, address_cells, two_cells, sizeof(two_cells));
    fdt_property(&builder, size_cells, one_cell, sizeof(one_cell));

    fdt_token(&builder, 1u);
    fdt_bytes(&builder, node_name, sizeof(node_name));
    fdt_align(&builder);
    fdt_property(&builder, compatible, compatible_value, sizeof(compatible_value));
    fdt_property(&builder, reg, reg_value, sizeof(reg_value));
    fdt_property(&builder, status, status_value, sizeof(status_value));
    fdt_token(&builder, 2u); /* end uart */
    fdt_token(&builder, 2u); /* end root */
    fdt_token(&builder, 9u); /* end */

    strings_offset = 56u + builder.structure_length;
    total_size = strings_offset + builder.strings_length;
    if (total_size > capacity) return 0u;
    memset(blob, 0, total_size);
    put_be32(blob, UINT32_C(0xd00dfeed));
    put_be32(blob + 4u, (uint32_t)total_size);
    put_be32(blob + 8u, 56u);
    put_be32(blob + 12u, (uint32_t)strings_offset);
    put_be32(blob + 16u, 40u);
    put_be32(blob + 20u, 17u);
    put_be32(blob + 24u, 16u);
    put_be32(blob + 28u, 0u);
    put_be32(blob + 32u, (uint32_t)builder.strings_length);
    put_be32(blob + 36u, (uint32_t)builder.structure_length);
    memcpy(blob + 56u, builder.structure, builder.structure_length);
    memcpy(blob + strings_offset, builder.strings, builder.strings_length);
    return total_size;
}

static int test_fdt_device_discovery(void) {
    uint8_t blob[1024];
    dak_fdt_inventory inventory;
    const size_t length = make_fdt(blob, sizeof(blob));
    CHECK(length != 0u);
    CHECK(dak_fdt_discover(blob, length, &inventory) == DAK_FIRMWARE_OK);
    CHECK(inventory.count == 1u);
    CHECK(strcmp(inventory.devices[0].name, "uart@1000") == 0);
    CHECK(strcmp(inventory.devices[0].compatible, "ns16550a") == 0);
    CHECK(inventory.devices[0].has_register_range == 1u);
    CHECK(inventory.devices[0].register_base == UINT64_C(0x1000));
    CHECK(inventory.devices[0].register_size == UINT64_C(0x100));
    CHECK(dak_fdt_discover(blob, length - 1u, &inventory) ==
          DAK_FIRMWARE_BAD_TABLE);
    return 1;
}

int main(void) {
    if (!test_smbios3_inventory() || !test_fdt_device_discovery()) return 1;
    puts("DAK SMBIOS and Device Tree inventory tests passed");
    return 0;
}
