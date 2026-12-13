#include "acpi_mcfg.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

typedef struct acpi_fixture {
    uint8_t rsdp[36];
    uint8_t xsdt[44];
    uint8_t mcfg[76];
} acpi_fixture;

static void write_u16(uint8_t *p, uint16_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
}
static void write_u32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
    p[2] = (uint8_t)(value >> 16u);
    p[3] = (uint8_t)(value >> 24u);
}
static void write_u64(uint8_t *p, uint64_t value) {
    write_u32(p, (uint32_t)value);
    write_u32(p + 4u, (uint32_t)(value >> 32u));
}
static void set_checksum(uint8_t *p, size_t length, size_t checksum_offset) {
    uint8_t sum = 0u;
    p[checksum_offset] = 0u;
    for (size_t i = 0u; i < length; ++i) sum = (uint8_t)(sum + p[i]);
    p[checksum_offset] = (uint8_t)(0u - sum);
}
static void make_header(uint8_t *p, const char signature[4], uint32_t length) {
    memcpy(p, signature, 4u);
    write_u32(p + 4u, length);
    p[8] = 1u;
}
static const uint8_t *fixture_map(void *context, uint64_t physical, size_t length) {
    acpi_fixture *f = (acpi_fixture *)context;
    if (physical == UINT64_C(0x1000) && length <= sizeof(f->xsdt)) return f->xsdt;
    if (physical == UINT64_C(0x2000) && length <= sizeof(f->mcfg)) return f->mcfg;
    return NULL;
}
static void fixture_init(acpi_fixture *f) {
    memset(f, 0, sizeof(*f));
    memcpy(f->rsdp, "RSD PTR ", 8u);
    f->rsdp[15] = 2u;
    write_u32(f->rsdp + 20u, sizeof(f->rsdp));
    write_u64(f->rsdp + 24u, UINT64_C(0x1000));
    set_checksum(f->rsdp, 20u, 8u);
    set_checksum(f->rsdp, sizeof(f->rsdp), 32u);

    make_header(f->xsdt, "XSDT", sizeof(f->xsdt));
    write_u64(f->xsdt + 36u, UINT64_C(0x2000));
    set_checksum(f->xsdt, sizeof(f->xsdt), 9u);

    make_header(f->mcfg, "MCFG", 60u);
    write_u64(f->mcfg + 44u, UINT64_C(0xb0000000));
    write_u16(f->mcfg + 52u, 0u);
    f->mcfg[54] = 0u;
    f->mcfg[55] = 255u;
    set_checksum(f->mcfg, 60u, 9u);
}

static int test_valid_xsdt_mcfg(void) {
    acpi_fixture fixture;
    dak_acpi_map_ops map;
    dak_pci_ecam_allocation allocations[2];
    size_t count = 0u;
    fixture_init(&fixture);
    map.context = &fixture;
    map.map = fixture_map;

    CHECK(dak_acpi_mcfg_discover(
        fixture.rsdp, &map, allocations, 2u, &count) == DAK_ACPI_MCFG_OK);
    CHECK(count == 1u);
    CHECK(allocations[0].base == UINT64_C(0xb0000000));
    CHECK(allocations[0].segment == 0u);
    CHECK(allocations[0].start_bus == 0u);
    CHECK(allocations[0].end_bus == 255u);
    return 1;
}

static int test_rejects_overlapping_ranges_and_reports_capacity(void) {
    acpi_fixture fixture;
    dak_acpi_map_ops map;
    dak_pci_ecam_allocation allocations[2];
    size_t count = 0u;

    fixture_init(&fixture);
    map.context = &fixture;
    map.map = fixture_map;
    make_header(fixture.mcfg, "MCFG", sizeof(fixture.mcfg));
    write_u64(fixture.mcfg + 60u, UINT64_C(0xc0000000));
    write_u16(fixture.mcfg + 68u, 0u);
    fixture.mcfg[70] = 128u;
    fixture.mcfg[71] = 255u;
    set_checksum(fixture.mcfg, sizeof(fixture.mcfg), 9u);
    CHECK(dak_acpi_mcfg_discover(
        fixture.rsdp, &map, allocations, 2u, &count) ==
        DAK_ACPI_MCFG_BAD_MCFG);

    fixture_init(&fixture);
    make_header(fixture.mcfg, "MCFG", sizeof(fixture.mcfg));
    fixture.mcfg[55] = 127u;
    write_u64(fixture.mcfg + 60u, UINT64_C(0xc0000000));
    write_u16(fixture.mcfg + 68u, 0u);
    fixture.mcfg[70] = 128u;
    fixture.mcfg[71] = 255u;
    set_checksum(fixture.mcfg, sizeof(fixture.mcfg), 9u);
    CHECK(dak_acpi_mcfg_discover(
        fixture.rsdp, &map, allocations, 1u, &count) ==
        DAK_ACPI_MCFG_CAPACITY);
    CHECK(count == 1u);
    return 1;
}

static int test_rejects_corruption_and_capacity(void) {
    acpi_fixture fixture;
    dak_acpi_map_ops map;
    dak_pci_ecam_allocation allocation;
    size_t count = 0u;
    fixture_init(&fixture);
    map.context = &fixture;
    map.map = fixture_map;

    fixture.rsdp[8] ^= 1u;
    CHECK(dak_acpi_mcfg_discover(
        fixture.rsdp, &map, &allocation, 1u, &count) ==
        DAK_ACPI_MCFG_BAD_RSDP);

    fixture_init(&fixture);
    fixture.mcfg[54] = 10u;
    fixture.mcfg[55] = 0u;
    set_checksum(fixture.mcfg, sizeof(fixture.mcfg), 9u);
    CHECK(dak_acpi_mcfg_discover(
        fixture.rsdp, &map, &allocation, 1u, &count) ==
        DAK_ACPI_MCFG_BAD_MCFG);

    fixture_init(&fixture);
    CHECK(dak_acpi_mcfg_discover(
        fixture.rsdp, &map, &allocation, 0u, &count) ==
        DAK_ACPI_MCFG_INVALID_ARGUMENT);
    return 1;
}

int main(void) {
    if (!test_valid_xsdt_mcfg() ||
        !test_rejects_corruption_and_capacity() ||
        !test_rejects_overlapping_ranges_and_reports_capacity()) return 1;
    puts("DAK ACPI MCFG tests passed");
    return 0;
}
