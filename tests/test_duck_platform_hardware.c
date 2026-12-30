#include "duck_cpu.h"
#include "duck_pci.h"
#include "duck_pci_ecam.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

typedef struct fake_pci_context {
    uint32_t read_count;
    uint8_t fail_bus;
} fake_pci_context;

static int fake_pci_read32(
    void *context,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
)
{
    fake_pci_context *fake = (fake_pci_context *)context;
    if (fake == NULL || value == NULL) return 0;
    ++fake->read_count;
    if (bus == fake->fail_bus) return 0;

    *value = UINT32_MAX;
    if (bus == 0u && device == 1u && function == 0u) {
        if (offset == 0x00u) *value = UINT32_C(0x12348086);
        else if (offset == 0x04u) *value = UINT32_C(0x00100007);
        else if (offset == 0x08u) *value = UINT32_C(0x06000002);
        else if (offset == 0x0cu) *value = 0u;
        else if (offset == 0x3cu) *value = UINT32_C(0x0000010b);
        else if (offset >= 0x10u && offset <= 0x24u) *value = (uint32_t)(0x1000u + offset);
    } else if (bus == 0u && device == 2u && function <= 1u) {
        if (offset == 0x00u)
            *value = function == 0u ? UINT32_C(0x56781234) : UINT32_C(0x9abc1234);
        else if (offset == 0x04u) *value = 0u;
        else if (offset == 0x08u) *value = UINT32_C(0x03000001);
        else if (offset == 0x0cu) *value = function == 0u ? UINT32_C(0x00800000) : 0u;
        else if (offset == 0x3cu) *value = 0u;
        else if (offset >= 0x10u && offset <= 0x24u) *value = 0u;
    }
    return 1;
}

static int test_cpu_probe(void)
{
    duck_cpu_info info;
    const duck_cpu_status status = duck_cpu_probe(&info);
#if defined(__x86_64__) || defined(_M_X64)
    CHECK(status == DUCK_CPU_OK);
    CHECK(info.vendor[0] != '\0');
    CHECK(duck_cpu_has(&info, 0u) != 0);
    CHECK(duck_cpu_has(NULL, 0u) == 0);
#else
    CHECK(status == DUCK_CPU_UNSUPPORTED_ARCH);
#endif
    CHECK(duck_cpu_probe(NULL) == DUCK_CPU_INVALID_ARGUMENT);
    return 1;
}

static int test_pci_scan(void)
{
    fake_pci_context fake = {0u, 0xffu};
    duck_pci_config_ops ops = {&fake, fake_pci_read32};
    duck_pci_device found[8];
    size_t count = 99u;
    duck_pci_status status = duck_pci_scan(&ops, 0u, 0u, found, 8u, &count);
    CHECK(status == DUCK_PCI_OK);
    CHECK(count == 3u);
    CHECK(found[0].vendor_id == 0x8086u);
    CHECK(found[0].device_id == 0x1234u);
    CHECK(found[0].class_code == 0x06u);
    CHECK(found[0].subclass == 0x00u);
    CHECK(found[0].bar_count == 6u);
    CHECK(found[0].interrupt_line == 0x0bu);
    CHECK(found[0].interrupt_pin == 0x01u);
    CHECK(found[1].device == 2u && found[1].function == 0u);
    CHECK(found[2].device == 2u && found[2].function == 1u);

    count = 0u;
    status = duck_pci_scan(&ops, 0u, 0u, found, 2u, &count);
    CHECK(status == DUCK_PCI_CAPACITY_EXHAUSTED);
    CHECK(count == 2u);

    CHECK(duck_pci_scan(&ops, 1u, 0u, found, 8u, &count) == DUCK_PCI_INVALID_ARGUMENT);
    CHECK(duck_pci_scan(NULL, 0u, 0u, found, 8u, &count) == DUCK_PCI_INVALID_ARGUMENT);
    CHECK(duck_pci_scan(&ops, 0u, 0u, NULL, 8u, &count) == DUCK_PCI_INVALID_ARGUMENT);
    CHECK(duck_pci_scan(&ops, 0u, 0u, found, 8u, NULL) == DUCK_PCI_INVALID_ARGUMENT);

    fake.fail_bus = 0u;
    count = 0u;
    status = duck_pci_scan(&ops, 0u, 0u, found, 8u, &count);
    CHECK(status == DUCK_PCI_IO_ERROR);
    CHECK(count == 0u);
    return 1;
}


static void write_le16(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)(value & 0xffu);
    out[1] = (uint8_t)(value >> 8u);
}

static void write_le32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value & 0xffu);
    out[1] = (uint8_t)((value >> 8u) & 0xffu);
    out[2] = (uint8_t)((value >> 16u) & 0xffu);
    out[3] = (uint8_t)(value >> 24u);
}

static void write_le64(uint8_t *out, uint64_t value)
{
    write_le32(out, (uint32_t)(value & UINT64_C(0xffffffff)));
    write_le32(out + 4u, (uint32_t)(value >> 32u));
}

static void make_mcfg(uint8_t table[60])
{
    uint8_t sum = 0u;
    size_t index;
    (void)memset(table, 0, 60u);
    table[0] = 'M'; table[1] = 'C'; table[2] = 'F'; table[3] = 'G';
    write_le32(table + 4u, 60u);
    table[8] = 1u;
    write_le64(table + 44u, UINT64_C(0xe0000000));
    write_le16(table + 52u, 0u);
    table[54] = 4u;
    table[55] = 4u;
    for (index = 0u; index < 60u; ++index) sum = (uint8_t)(sum + table[index]);
    table[9] = (uint8_t)(0u - sum);
}

static int test_pci_ecam(void)
{
    uint8_t table[60];
    duck_pci_ecam_window windows[1];
    duck_pci_ecam_mapping mapping;
    size_t count = 0u;
    static _Alignas(4096) uint8_t ecam_memory[UINT32_C(0x100000)];
    volatile uint32_t *register_value;
    uint32_t value = 0u;

    make_mcfg(table);
    CHECK(duck_pci_ecam_parse_mcfg(table, sizeof(table), windows, 1u, &count) == DUCK_PCI_ECAM_OK);
    CHECK(count == 1u);
    CHECK(windows[0].physical_base == UINT64_C(0xe0000000));
    CHECK(windows[0].segment_group == 0u);
    CHECK(windows[0].start_bus == 4u && windows[0].end_bus == 4u);

    table[9] = (uint8_t)(table[9] ^ 1u);
    CHECK(duck_pci_ecam_parse_mcfg(table, sizeof(table), windows, 1u, &count) == DUCK_PCI_ECAM_CHECKSUM_ERROR);
    make_mcfg(table);
    CHECK(duck_pci_ecam_parse_mcfg(table, 20u, windows, 1u, &count) == DUCK_PCI_ECAM_INVALID_MCFG);
    CHECK(duck_pci_ecam_parse_mcfg(table, sizeof(table), windows, 0u, &count) == DUCK_PCI_ECAM_INVALID_ARGUMENT);

    CHECK(duck_pci_ecam_bind(&mapping, &windows[0], ecam_memory, UINT64_C(0x100000) - 1u) == DUCK_PCI_ECAM_MAPPING_TOO_SMALL);
    CHECK(duck_pci_ecam_bind(&mapping, &windows[0], ecam_memory, UINT64_C(0x100000)) == DUCK_PCI_ECAM_OK);
    register_value = (volatile uint32_t *)(void *)(ecam_memory + (3u << 15u) + (1u << 12u) + 0x10u);
    *register_value = UINT32_C(0xfeedc0de);
    CHECK(duck_pci_ecam_read32(&mapping, 4u, 3u, 1u, 0x10u, &value) != 0);
    CHECK(value == UINT32_C(0xfeedc0de));
    CHECK(duck_pci_ecam_read32(&mapping, 5u, 3u, 1u, 0x10u, &value) == 0);
    CHECK(duck_pci_ecam_read32(&mapping, 4u, 32u, 1u, 0x10u, &value) == 0);
    CHECK(duck_pci_ecam_read32(&mapping, 4u, 3u, 1u, 0x11u, &value) == 0);
    CHECK(duck_pci_ecam_read32(NULL, 4u, 3u, 1u, 0x10u, &value) == 0);
    return 1;
}

int main(void)
{
    if (!test_cpu_probe() || !test_pci_scan() || !test_pci_ecam()) return 1;
    puts("Duck platform hardware tests: ok");
    return 0;
}
