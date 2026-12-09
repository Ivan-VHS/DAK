#ifdef NDEBUG
#undef NDEBUG
#endif

#include "duckos/firmware.h"
#include "cpu.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t acpi[4096];
    uint8_t smbios[1024];
} FirmwareFixture;

static FirmwareFixture fixture;

static void put_u16(uint8_t *bytes, uint16_t value) {
    bytes[0] = (uint8_t)(value & 0xffU);
    bytes[1] = (uint8_t)(value >> 8U);
}

static void put_u32(uint8_t *bytes, uint32_t value) {
    bytes[0] = (uint8_t)(value & 0xffU);
    bytes[1] = (uint8_t)((value >> 8U) & 0xffU);
    bytes[2] = (uint8_t)((value >> 16U) & 0xffU);
    bytes[3] = (uint8_t)(value >> 24U);
}

static void put_u64(uint8_t *bytes, uint64_t value) {
    put_u32(bytes, (uint32_t)value);
    put_u32(bytes + 4U, (uint32_t)(value >> 32U));
}

static uint8_t sum_bytes(const uint8_t *bytes, size_t length) {
    uint8_t sum = 0U;
    for (size_t i = 0U; i < length; ++i) sum = (uint8_t)(sum + bytes[i]);
    return sum;
}

static void set_checksum(uint8_t *bytes, size_t length, size_t checksum_offset) {
    bytes[checksum_offset] = 0U;
    bytes[checksum_offset] = (uint8_t)(0U - sum_bytes(bytes, length));
}

static void set_sdt(uint8_t *table, const char signature[4], uint32_t length) {
    memcpy(table, signature, 4U);
    put_u32(table + 4U, length);
    table[8U] = 6U;
    memcpy(table + 10U, "DAK   ", 6U);
    memcpy(table + 16U, "POWERTEST", 9U);
    put_u32(table + 24U, 1U);
    memcpy(table + 28U, "DAK ", 4U);
}

static void finish_sdt(uint8_t *table, uint32_t length) {
    set_checksum(table, length, 9U);
}

static void build_acpi_fixture(void) {
    uint8_t *rsdp = fixture.acpi;
    uint8_t *xsdt = fixture.acpi + 128U;
    uint8_t *madt = fixture.acpi + 256U;
    uint8_t *fadt = fixture.acpi + 512U;
    const uint64_t madt_address = (uint64_t)(uintptr_t)madt;
    const uint64_t fadt_address = (uint64_t)(uintptr_t)fadt;

    memset(fixture.acpi, 0, sizeof(fixture.acpi));
    set_sdt(xsdt, "XSDT", 52U);
    put_u64(xsdt + 36U, madt_address);
    put_u64(xsdt + 44U, fadt_address);
    finish_sdt(xsdt, 52U);

    set_sdt(madt, "APIC", 92U);
    put_u32(madt + 36U, UINT32_C(0xfee00000));
    put_u32(madt + 40U, 1U);
    madt[44U] = 0U;
    madt[45U] = 8U;
    madt[46U] = 0U;
    madt[47U] = 0U;
    put_u32(madt + 48U, 1U);
    madt[52U] = 9U;
    madt[53U] = 16U;
    put_u32(madt + 56U, 257U);
    put_u32(madt + 60U, 3U);
    put_u32(madt + 64U, 12U);
    madt[68U] = 1U;
    madt[69U] = 12U;
    madt[80U] = 5U;
    madt[81U] = 12U;
    put_u64(madt + 84U, UINT64_C(0xfee01000));
    finish_sdt(madt, 92U);

    set_sdt(fadt, "FACP", 116U);
    fadt[45U] = 2U;
    put_u32(fadt + 112U, (UINT32_C(1) << 20U) | (UINT32_C(1) << 21U));
    finish_sdt(fadt, 116U);

    memcpy(rsdp, "RSD PTR ", 8U);
    memcpy(rsdp + 9U, "DAKOS ", 6U);
    rsdp[15U] = 2U;
    put_u32(rsdp + 16U, 0U);
    put_u32(rsdp + 20U, 36U);
    put_u64(rsdp + 24U, (uint64_t)(uintptr_t)xsdt);
    set_checksum(rsdp, 20U, 8U);
    set_checksum(rsdp, 36U, 32U);
}

static void build_smbios3_fixture(void) {
    uint8_t *entry = fixture.smbios;
    uint8_t *table = fixture.smbios + 64U;
    memset(fixture.smbios, 0, sizeof(fixture.smbios));
    table[0U] = 0U;
    table[1U] = 4U;
    table[4U] = 0U;
    table[5U] = 0U;
    table[6U] = 127U;
    table[7U] = 4U;
    table[10U] = 0U;
    table[11U] = 0U;
    memcpy(entry, "_SM3_", 5U);
    entry[6U] = 24U;
    entry[7U] = 3U;
    entry[8U] = 5U;
    entry[9U] = 0U;
    entry[10U] = 1U;
    put_u32(entry + 12U, 12U);
    put_u64(entry + 16U, (uint64_t)(uintptr_t)table);
    set_checksum(entry, 24U, 5U);
}

static dak_firmware_sources fixture_sources(dakos_memory_region regions[2]) {
    regions[0].base = (uint64_t)(uintptr_t)fixture.acpi;
    regions[0].length = sizeof(fixture.acpi);
    regions[0].type = DAK_MEMORY_ACPI_RECLAIMABLE;
    regions[0].flags = 0U;
    regions[1].base = (uint64_t)(uintptr_t)fixture.smbios;
    regions[1].length = sizeof(fixture.smbios);
    regions[1].type = DAK_MEMORY_RESERVED_MAPPED;
    regions[1].flags = 0U;

    dak_firmware_sources sources = {
        .rsdp = fixture.acpi,
        .smbios_entry_32 = NULL,
        .smbios_entry_64 = fixture.smbios,
        .hhdm_offset = 0U,
        .memory_regions = regions,
        .memory_region_count = 2U
    };
    return sources;
}

static void test_acpi_madt_fadt_and_smbios3(void) {
    dakos_memory_region regions[2];
    dak_firmware_sources sources;
    dak_firmware_inventory inventory;
    build_acpi_fixture();
    build_smbios3_fixture();
    sources = fixture_sources(regions);

    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.acpi.status == DAK_FIRMWARE_OK);
    assert(inventory.acpi.present == 1U);
    assert(inventory.acpi.xsdt_used == 1U);
    assert(inventory.acpi.acpi_table_count == 2U);
    assert(inventory.acpi.madt_present == 1U);
    assert(inventory.acpi.madt_processor_entries == 2U);
    assert(inventory.acpi.madt_enabled_processors == 2U);
    assert(inventory.acpi.cpu_count == 2U);
    assert(inventory.acpi.cpus[0].apic_id == 0U);
    assert(inventory.acpi.cpus[1].apic_id == 257U);
    assert(inventory.acpi.cpus[1].source == DAK_FIRMWARE_CPU_X2APIC);
    assert(inventory.acpi.madt_io_apic_count == 1U);
    assert(inventory.acpi.local_apic_address == UINT64_C(0xfee01000));
    assert(inventory.acpi.fadt_present == 1U);
    assert(inventory.acpi.fadt_preferred_profile == 2U);
    assert(inventory.acpi.fadt_hardware_reduced == 1U);
    assert(inventory.acpi.fadt_low_power_s0_idle == 1U);

    assert(inventory.smbios.status == DAK_FIRMWARE_OK);
    assert(inventory.smbios.present == 1U);
    assert(inventory.smbios.entry_point_is_64_bit == 1U);
    assert(inventory.smbios.major_version == 3U);
    assert(inventory.smbios.minor_version == 5U);
    assert(inventory.smbios.structure_count == 2U);
    assert(inventory.smbios.table_bytes == 12U);
}

static void test_acpi_checksum_and_region_rejection(void) {
    dakos_memory_region regions[2];
    dak_firmware_sources sources;
    dak_firmware_inventory inventory;
    build_acpi_fixture();
    build_smbios3_fixture();
    sources = fixture_sources(regions);

    fixture.acpi[8U] ^= 1U;
    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.acpi.status == DAK_FIRMWARE_BAD_CHECKSUM);
    assert(inventory.smbios.status == DAK_FIRMWARE_OK);

    build_acpi_fixture();
    regions[0].length = 16U;
    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.acpi.status == DAK_FIRMWARE_OUT_OF_RANGE);

    build_acpi_fixture();
    finish_sdt(fixture.acpi + 128U, 52U);
    fixture.acpi[128U + 9U] ^= 1U;
    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.acpi.status == DAK_FIRMWARE_BAD_CHECKSUM);

    build_acpi_fixture();
    regions[1].base = regions[0].base;
    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_INVALID_ARGUMENT);
}

static void test_malformed_madt_subtable_is_rejected(void) {
    dakos_memory_region regions[2];
    dak_firmware_sources sources;
    dak_firmware_inventory inventory;
    build_acpi_fixture();
    build_smbios3_fixture();
    sources = fixture_sources(regions);

    fixture.acpi[256U + 45U] = 1U;
    finish_sdt(fixture.acpi + 256U, 92U);
    finish_sdt(fixture.acpi + 128U, 52U);
    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.acpi.status == DAK_FIRMWARE_MALFORMED);
}


static void test_xsdt_falls_back_to_valid_rsdt(void) {
    dak_firmware_inventory inventory;
    dakos_memory_region region;
    dak_firmware_sources sources;
    uint8_t *rsdp;
    uint8_t *xsdt;
    uint8_t *rsdt;
    const uint64_t physical_base = UINT64_C(0x100000);
    const uint64_t hhdm_offset =
        (uint64_t)(uintptr_t)fixture.acpi - physical_base;

    build_acpi_fixture();
    rsdp = fixture.acpi;
    xsdt = fixture.acpi + 128U;
    rsdt = fixture.acpi + 640U;
    set_sdt(rsdt, "RSDT", 40U);
    put_u32(rsdt + 36U, (uint32_t)(physical_base + 256U));
    finish_sdt(rsdt, 40U);

    put_u32(rsdp + 16U, (uint32_t)(physical_base + 640U));
    put_u64(rsdp + 24U, physical_base + 128U);
    xsdt[9U] ^= 1U;
    set_checksum(rsdp, 20U, 8U);
    set_checksum(rsdp, 36U, 32U);

    region.base = physical_base;
    region.length = sizeof(fixture.acpi);
    region.type = DAK_MEMORY_ACPI_RECLAIMABLE;
    region.flags = 0U;
    sources.rsdp = rsdp;
    sources.smbios_entry_32 = NULL;
    sources.smbios_entry_64 = NULL;
    sources.hhdm_offset = hhdm_offset;
    sources.memory_regions = &region;
    sources.memory_region_count = 1U;

    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.acpi.status == DAK_FIRMWARE_OK);
    assert(inventory.acpi.present == 1U);
    assert(inventory.acpi.xsdt_used == 0U);
    assert(inventory.acpi.madt_present == 1U);
    assert(inventory.acpi.cpu_count == 2U);
}

static void test_duplicate_madt_apic_id_is_rejected(void) {
    dakos_memory_region regions[2];
    dak_firmware_sources sources;
    dak_firmware_inventory inventory;
    build_acpi_fixture();
    build_smbios3_fixture();
    sources = fixture_sources(regions);

    put_u32(fixture.acpi + 256U + 56U, 0U);
    finish_sdt(fixture.acpi + 256U, 92U);
    finish_sdt(fixture.acpi + 128U, 52U);

    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.acpi.status == DAK_FIRMWARE_MALFORMED);
}

static void test_smbios_truncated_record_header_is_rejected(void) {
    dakos_memory_region regions[2];
    dak_firmware_sources sources;
    dak_firmware_inventory inventory;
    uint8_t *entry;

    build_acpi_fixture();
    build_smbios3_fixture();
    sources = fixture_sources(regions);
    entry = fixture.smbios;
    put_u32(entry + 12U, 7U);
    set_checksum(entry, 24U, 5U);
    fixture.smbios[64U + 6U] = 127U;

    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.smbios.status == DAK_FIRMWARE_MALFORMED);
}

static void test_smbios32_entrypoint_and_checksum(void) {
    dak_firmware_sources sources;
    dak_firmware_inventory inventory;
    dakos_memory_region region;
    uint8_t *entry = fixture.smbios + 128U;
    uint8_t *table = fixture.smbios + 192U;
    const uint64_t hhdm = (uint64_t)(uintptr_t)fixture.smbios - UINT64_C(0x10000);

    memset(fixture.smbios, 0, sizeof(fixture.smbios));
    table[0U] = 0U;
    table[1U] = 4U;
    table[4U] = 0U;
    table[5U] = 0U;
    table[6U] = 127U;
    table[7U] = 4U;
    table[10U] = 0U;
    table[11U] = 0U;

    memcpy(entry, "_SM_", 4U);
    entry[5U] = 31U;
    entry[6U] = 2U;
    entry[7U] = 8U;
    memcpy(entry + 16U, "_DMI_", 5U);
    put_u16(entry + 22U, 12U);
    put_u32(entry + 24U, UINT32_C(0x100c0));
    put_u16(entry + 28U, 2U);
    entry[30U] = 0x28U;
    set_checksum(entry + 16U, 15U, 5U);
    set_checksum(entry, 31U, 4U);

    region.base = UINT64_C(0x10000);
    region.length = sizeof(fixture.smbios);
    region.type = DAK_MEMORY_RESERVED_MAPPED;
    region.flags = 0U;
    sources.rsdp = NULL;
    sources.smbios_entry_32 = entry;
    sources.smbios_entry_64 = NULL;
    sources.hhdm_offset = hhdm;
    sources.memory_regions = &region;
    sources.memory_region_count = 1U;

    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.acpi.status == DAK_FIRMWARE_NOT_PRESENT);
    assert(inventory.smbios.status == DAK_FIRMWARE_OK);
    assert(inventory.smbios.present == 1U);
    assert(inventory.smbios.entry_point_is_64_bit == 0U);
    assert(inventory.smbios.major_version == 2U);
    assert(inventory.smbios.minor_version == 8U);
    assert(inventory.smbios.structure_count == 2U);

    entry[4U] ^= 1U;
    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.smbios.status == DAK_FIRMWARE_BAD_CHECKSUM);
}

static void test_smbios3_bad_table_terminator_is_rejected(void) {
    dakos_memory_region regions[2];
    dak_firmware_sources sources;
    dak_firmware_inventory inventory;
    build_acpi_fixture();
    build_smbios3_fixture();
    sources = fixture_sources(regions);
    fixture.smbios[64U + 10U] = 0x7fU;
    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_OK);
    assert(inventory.smbios.status == DAK_FIRMWARE_MALFORMED);
}

static void test_read_only_cpuid_inventory(void) {
    duckos_x86_64_cpu_info cpu;
    assert(duckos_x86_64_cpu_probe(&cpu) == 1);
    assert(cpu.vendor[0] != '\0');
    assert(cpu.vendor[12] == '\0');
    assert(cpu.max_basic_leaf >= 1U);
    assert(cpu.family != 0U);
    assert(cpu.logical_processors_per_package != 0U);
}

static void test_absent_and_invalid_inputs(void) {
    dak_firmware_sources sources;
    dak_firmware_inventory inventory;
    memset(&sources, 0, sizeof(sources));
    assert(dak_firmware_discover(&sources, &inventory) == DAK_FIRMWARE_NOT_PRESENT);
    assert(inventory.acpi.status == DAK_FIRMWARE_NOT_PRESENT);
    assert(inventory.smbios.status == DAK_FIRMWARE_NOT_PRESENT);
    assert(dak_firmware_discover(NULL, &inventory) == DAK_FIRMWARE_INVALID_ARGUMENT);
    assert(dak_firmware_discover(&sources, NULL) == DAK_FIRMWARE_INVALID_ARGUMENT);
    assert(strcmp(dak_firmware_status_name(DAK_FIRMWARE_BAD_CHECKSUM), "bad-checksum") == 0);
}

int main(void) {
    test_acpi_madt_fadt_and_smbios3();
    test_acpi_checksum_and_region_rejection();
    test_malformed_madt_subtable_is_rejected();
    test_xsdt_falls_back_to_valid_rsdt();
    test_duplicate_madt_apic_id_is_rejected();
    test_smbios_truncated_record_header_is_rejected();
    test_smbios32_entrypoint_and_checksum();
    test_smbios3_bad_table_terminator_is_rejected();
    test_read_only_cpuid_inventory();
    test_absent_and_invalid_inputs();
    puts("DAK firmware inventory tests passed");
    return 0;
}
