#include "duck_cpu.h"
#include "duck_pci.h"

#include <stdint.h>
#include <stdio.h>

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

int main(void)
{
    if (!test_cpu_probe() || !test_pci_scan()) return 1;
    puts("Duck platform hardware tests: ok");
    return 0;
}
