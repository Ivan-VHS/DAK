#include "firmware_runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

typedef struct acpi_fixture {
    uint8_t bytes[4096];
} acpi_fixture;

static void put16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
}
static void put32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
    p[2] = (uint8_t)(value >> 16u);
    p[3] = (uint8_t)(value >> 24u);
}
static void put64(uint8_t *p, uint64_t value)
{
    put32(p, (uint32_t)value);
    put32(p + 4u, (uint32_t)(value >> 32u));
}
static void checksum(uint8_t *p, size_t length, size_t offset)
{
    uint8_t sum = 0u;
    p[offset] = 0u;
    for (size_t i = 0u; i < length; ++i) sum = (uint8_t)(sum + p[i]);
    p[offset] = (uint8_t)(0u - sum);
}
static void make_header(uint8_t *p, const char signature[4], uint32_t length)
{
    memcpy(p, signature, 4u);
    put32(p + 4u, length);
    p[8] = 1u;
}
static void fixture_init(acpi_fixture *fixture)
{
    const uint64_t base = (uint64_t)(uintptr_t)fixture->bytes;
    uint8_t *rsdp = fixture->bytes;
    uint8_t *xsdt = fixture->bytes + 0x100u;
    uint8_t *mcfg = fixture->bytes + 0x200u;
    uint8_t *madt = fixture->bytes + 0x300u;

    memset(fixture, 0, sizeof(*fixture));

    memcpy(rsdp, "RSD PTR ", 8u);
    rsdp[15] = 2u;
    put32(rsdp + 20u, 36u);
    put64(rsdp + 24u, base + 0x100u);
    checksum(rsdp, 20u, 8u);
    checksum(rsdp, 36u, 32u);

    make_header(xsdt, "XSDT", 52u);
    put64(xsdt + 36u, base + 0x200u);
    put64(xsdt + 44u, base + 0x300u);
    checksum(xsdt, 52u, 9u);

    make_header(mcfg, "MCFG", 60u);
    put64(mcfg + 44u, UINT64_C(0xe0000000));
    put16(mcfg + 52u, 0u);
    mcfg[54] = 0u;
    mcfg[55] = 255u;
    checksum(mcfg, 60u, 9u);

    make_header(madt, "APIC", 44u);
    put32(madt + 36u, UINT32_C(0xfee00000));
    put32(madt + 40u, 1u);
    checksum(madt, 44u, 9u);
}

static int test_validated_firmware_inventory(void)
{
    acpi_fixture fixture;
    struct limine_memmap_entry memory_entry;
    struct limine_memmap_entry *entries[1];
    struct limine_memmap_response memory_map;
    duck_native_firmware_runtime runtime;

    fixture_init(&fixture);
    memory_entry.base = (uint64_t)(uintptr_t)fixture.bytes;
    memory_entry.length = sizeof(fixture.bytes);
    memory_entry.type = LIMINE_MEMMAP_ACPI_RECLAIMABLE;
    entries[0] = &memory_entry;
    memory_map.revision = 0u;
    memory_map.entry_count = 1u;
    memory_map.entries = entries;

    CHECK(duck_native_firmware_discover(
        fixture.bytes, &memory_map, 0u, &runtime) == 1);
    CHECK(runtime.rsdp_valid == 1u);
    CHECK(runtime.mcfg_valid == 1u);
    CHECK(runtime.madt_valid == 1u);
    CHECK(runtime.mcfg_count == 1u);
    CHECK(runtime.mcfg[0].base == UINT64_C(0xe0000000));
    CHECK(runtime.mcfg[0].start_bus == 0u);
    CHECK(runtime.mcfg[0].end_bus == 255u);
    CHECK(runtime.madt.local_apic_address == UINT64_C(0xfee00000));
    return 1;
}

static int test_rejects_unapproved_ram_range(void)
{
    acpi_fixture fixture;
    struct limine_memmap_entry memory_entry;
    struct limine_memmap_entry *entries[1];
    struct limine_memmap_response memory_map;
    duck_native_firmware_runtime runtime;

    fixture_init(&fixture);
    memory_entry.base = (uint64_t)(uintptr_t)fixture.bytes;
    memory_entry.length = sizeof(fixture.bytes);
    memory_entry.type = LIMINE_MEMMAP_USABLE;
    entries[0] = &memory_entry;
    memory_map.revision = 0u;
    memory_map.entry_count = 1u;
    memory_map.entries = entries;

    CHECK(duck_native_firmware_discover(
        fixture.bytes, &memory_map, 0u, &runtime) == 0);
    return 1;
}

int main(void)
{
    if (!test_validated_firmware_inventory() ||
        !test_rejects_unapproved_ram_range()) return 1;
    puts("Duck native ACPI firmware discovery tests passed");
    return 0;
}
