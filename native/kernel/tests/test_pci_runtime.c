#include "pci_runtime.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

typedef struct mock_pci { uint32_t reads; } mock_pci;

static int mock_read32(void *context, uint8_t bus, uint8_t device,
                       uint8_t function, uint16_t offset, uint32_t *value)
{
    mock_pci *mock = (mock_pci *)context;
    if (mock == NULL || value == NULL) return 0;
    ++mock->reads;
    *value = UINT32_MAX;
    if (bus != 0u || function != 0u) return 1;

    if (device == 1u) {
        switch (offset) {
        case 0x00u: *value = UINT32_C(0x11111234); break;
        case 0x04u: *value = 0u; break;
        case 0x08u: *value = UINT32_C(0x06040000); break;
        case 0x0cu: *value = UINT32_C(0x00010000); break;
        case 0x18u: *value = UINT32_C(0x00010100); break;
        case 0x3cu: *value = UINT32_C(0x00000100); break;
        default: if (offset >= 0x10u && offset <= 0x14u) *value = 0u; break;
        }
        return 1;
    }

    if (device == 2u) {
        switch (offset) {
        case 0x00u: *value = UINT32_C(0x100e8086); break;
        case 0x04u: *value = 0u; break;
        case 0x08u: *value = UINT32_C(0x02000001); break;
        case 0x0cu: *value = 0u; break;
        case 0x2cu: *value = UINT32_C(0x00018086); break;
        case 0x3cu: *value = UINT32_C(0x00000100); break;
        case 0x10u: *value = UINT32_C(0xfebc0000); break;
        default: if (offset >= 0x14u && offset <= 0x24u) *value = 0u; break;
        }
        return 1;
    }
    return 1;
}

static int test_pci_binding(void)
{
    duck_device_registry devices;
    duck_native_pci_runtime runtime;
    mock_pci mock = {0u};
    dak_pci_config_ops ops = {&mock, mock_read32, DAK_PCI_CONFIG_SPACE_SIZE, 0u};

    duck_device_registry_init(&devices);
    CHECK(duck_native_pci_runtime_init(&runtime, &devices, &ops) == DUCK_NATIVE_PCI_OK);
    CHECK(runtime.scan_complete == 1u);
    CHECK(runtime.function_count == 2u);
    CHECK(runtime.binding.discovered == 2u);
    CHECK(runtime.binding.bound == 1u);
    CHECK(runtime.binding.unbound == 1u);
    CHECK(runtime.binding.failed == 0u);
    CHECK(runtime.driver_registry.count == 1u);
    CHECK(devices.count == 2u);

    const duck_device_record *bridge =
        duck_device_registry_find(&devices, "pci-00:01.0");
    const duck_device_record *network =
        duck_device_registry_find(&devices, "pci-00:02.0");
    CHECK(bridge != NULL && network != NULL);
    CHECK(bridge->state == DUCK_DEVICE_BOUND);
    CHECK(strcmp(bridge->driver_id, "dak-pci-bridge") == 0);
    CHECK(network->state == DUCK_DEVICE_ENUMERATED);
    CHECK(network->driver_id[0] == '\0');
    CHECK(network->pci_vendor_id == 0x8086u);
    CHECK(network->pci_device_id == 0x100eu);
    CHECK(network->pci_bar_assigned[0] == 1u);
    CHECK(network->pci_bar_bases[0] == UINT64_C(0xfebc0000));
    CHECK(mock.reads > 1000u);
    return 1;
}

int main(void)
{
    if (!test_pci_binding()) return 1;
    puts("Duck native PCI binding tests passed");
    return 0;
}
