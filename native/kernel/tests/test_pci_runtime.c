#include "pci_runtime.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

typedef struct mock_pci {
    uint32_t reads;
    uint32_t writes;
    uint32_t command[4];
    uint32_t e1000_bar0;
    uint8_t e1000_bar0_probe;
    uint8_t decode_disabled_during_probe;
    uint32_t xhci_bar0;
    uint8_t xhci_bar0_probe;
    uint8_t xhci_decode_disabled_during_probe;
} mock_pci;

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
        case 0x04u: *value = mock->command[device]; break;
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
        case 0x04u: *value = mock->command[device]; break;
        case 0x08u: *value = UINT32_C(0x02000001); break;
        case 0x0cu: *value = 0u; break;
        case 0x2cu: *value = UINT32_C(0x00018086); break;
        case 0x3cu: *value = UINT32_C(0x00000100); break;
        case 0x10u: *value = mock->e1000_bar0_probe != 0u ? UINT32_C(0xfffe0000) : mock->e1000_bar0; break;
        default: if (offset >= 0x14u && offset <= 0x24u) *value = 0u; break;
        }
        return 1;
    }
    if (device == 3u) {
        switch (offset) {
        case 0x00u: *value = UINT32_C(0x12348086); break;
        case 0x04u: *value = mock->command[device]; break;
        case 0x08u: *value = UINT32_C(0x0c033001); break;
        case 0x0cu: *value = 0u; break;
        case 0x2cu: *value = UINT32_C(0x00018086); break;
        case 0x3cu: *value = UINT32_C(0x00000100); break;
        case 0x10u:
            *value = mock->xhci_bar0_probe != 0u
                ? UINT32_C(0xffff0000) : mock->xhci_bar0;
            break;
        default: if (offset >= 0x14u && offset <= 0x24u) *value = 0u; break;
        }
        return 1;
    }
    return 1;
}

static int mock_write32(void *context, uint8_t bus, uint8_t device,
                        uint8_t function, uint16_t offset, uint32_t value)
{
    mock_pci *mock = (mock_pci *)context;
    if (mock == NULL || bus != 0u || function != 0u || device >= 4u) return 0;
    ++mock->writes;
    if (offset == 0x04u) {
        mock->command[device] = value & UINT32_C(0x0000ffff);
        return 1;
    }
    if (device == 2u && offset == 0x10u) {
        if (value == UINT32_MAX) {
            mock->decode_disabled_during_probe =
                (mock->command[device] & UINT32_C(0x0007)) == 0u ? 1u : 0u;
            mock->e1000_bar0_probe = 1u;
        } else {
            mock->e1000_bar0 = value;
            mock->e1000_bar0_probe = 0u;
        }
    }
    if (device == 3u && offset == 0x10u) {
        if (value == UINT32_MAX) {
            mock->xhci_decode_disabled_during_probe =
                (mock->command[device] & UINT32_C(0x0007)) == 0u ? 1u : 0u;
            mock->xhci_bar0_probe = 1u;
        } else {
            mock->xhci_bar0 = value;
            mock->xhci_bar0_probe = 0u;
        }
    }
    return 1;
}

static int test_pci_binding(void)
{
    duck_device_registry devices;
    duck_native_pci_runtime runtime;
    mock_pci mock = {
        0u, 0u, {0u, 7u, 7u, 7u},
        UINT32_C(0xfebc0000), 0u, 0u,
        UINT32_C(0xfebd0000), 0u, 0u
    };
    fake_mmio_backend mmio_backend = {0};
    dak_mmio_ops mmio_ops = {&mmio_backend, fake_mmio_map, fake_mmio_unmap};
    dak_mmio_manager mmio_manager;
    dak_dma_manager dma_manager;
    dak_pci_config_ops ops = {
        &mock, mock_read32, DAK_PCI_CONFIG_SPACE_SIZE, 0u, mock_write32
    };

    /* xHCI 1.0: 32 slots, 8 interrupters, 4 ports, non-overlapping windows. */
    store_mmio32(&mmio_backend, 0x00u, UINT32_C(0x01000040));
    store_mmio32(&mmio_backend, 0x04u, UINT32_C(0x04000820));
    store_mmio32(&mmio_backend, 0x14u, UINT32_C(0x00001000));
    store_mmio32(&mmio_backend, 0x18u, UINT32_C(0x00002000));
    store_mmio32(&mmio_backend, 0x44u, 1u); /* USBSTS.HCHalted */

    dak_mmio_manager_init(&mmio_manager, &mmio_ops);
    dak_dma_manager_init(&dma_manager, NULL, 0, 0);
    duck_device_registry_init(&devices);
    CHECK(duck_native_pci_runtime_init(&runtime, &devices, &ops,
                                       &mmio_manager, &dma_manager) == DUCK_NATIVE_PCI_OK);
    CHECK(runtime.scan_complete == 1u);
    CHECK(runtime.bar_sizing_complete == 1u);
    CHECK(runtime.function_count == 3u);
    CHECK(runtime.binding.discovered == 3u);
    CHECK(runtime.binding.bound == 2u);
    CHECK(runtime.binding.unbound == 0u);
    CHECK(runtime.binding.failed == 1u);
    CHECK(runtime.driver_registry.count == 3u);
    CHECK(devices.count == 3u);
    CHECK(runtime.xhci.count == 1u);
    CHECK(mmio_backend.maps == 1u);
    CHECK(mmio_backend.unmaps == 0u);
    CHECK(mmio_manager.count == 1u);
    CHECK(mmio_backend.mapped_physical == UINT64_C(0xfebd0000));
    CHECK(mmio_backend.mapped_length == 65536u);
    CHECK((mmio_backend.mapped_attributes & DAK_MMIO_UNCACHED) != 0u);
    CHECK((mmio_backend.mapped_attributes & DAK_MMIO_DEVICE) != 0u);

    const duck_device_record *bridge =
        duck_device_registry_find(&devices, "pci-00:01.0");
    const duck_device_record *network =
        duck_device_registry_find(&devices, "pci-00:02.0");
    const duck_device_record *xhci =
        duck_device_registry_find(&devices, "pci-00:03.0");
    CHECK(bridge != NULL && network != NULL && xhci != NULL);
    CHECK(bridge->state == DUCK_DEVICE_BOUND);
    CHECK(strcmp(bridge->driver_id, "dak-pci-bridge") == 0);
    CHECK(network->state == DUCK_DEVICE_DEGRADED);
    CHECK(network->driver_id[0] == '\0');
    CHECK(network->pci_vendor_id == 0x8086u);
    CHECK(network->pci_device_id == 0x100eu);
    CHECK(network->pci_bar_assigned[0] == 1u);
    CHECK(network->pci_bar_bases[0] == UINT64_C(0xfebc0000));
    CHECK(network->pci_bar_sizes[0] == UINT64_C(0x20000));
    const dak_pci_function *network_function = &runtime.functions[1];
    CHECK(network_function->device.resource_count == 1u);
    CHECK(network_function->device.resources[0].type == DAK_RESOURCE_MMIO);
    CHECK(network_function->device.resources[0].start == UINT64_C(0xfebc0000));
    CHECK(network_function->device.resources[0].length == UINT64_C(0x20000));
    CHECK(xhci->state == DUCK_DEVICE_BOUND);
    CHECK(strcmp(xhci->driver_id, "dak-xhci-capability") == 0);
    CHECK(xhci->pci_class_code == 0x0cu);
    CHECK(xhci->pci_subclass == 0x03u);
    CHECK(xhci->pci_programming_interface == 0x30u);
    CHECK(runtime.xhci.controllers[0].interface_version == 0x0100u);
    CHECK(runtime.xhci.controllers[0].max_ports == 4u);
    CHECK(runtime.xhci.controllers[0].max_slots == 32u);
    CHECK(runtime.xhci.controllers[0].max_interrupters == 8u);
    CHECK(runtime.xhci.controllers[0].state == DUCK_XHCI_HALTED);
    CHECK(runtime.xhci.controllers[0].usb_status == 1u);
    CHECK(mock.xhci_bar0 == UINT32_C(0xfebd0000));
    CHECK(mock.xhci_bar0_probe == 0u);
    CHECK(mock.xhci_decode_disabled_during_probe == 1u);
    CHECK(mock.command[3] == 7u);
    CHECK(mock.e1000_bar0 == UINT32_C(0xfebc0000));
    CHECK(mock.e1000_bar0_probe == 0u);
    CHECK(mock.decode_disabled_during_probe == 1u);
    CHECK(mock.command[2] == 7u);
    CHECK(mock.writes > 0u);
    CHECK(mock.reads > 1000u);
    return 1;
}

static int test_xhci_probe_failure_unmaps_mmio(void)
{
    duck_device_registry devices;
    duck_native_pci_runtime runtime;
    mock_pci mock = {
        0u, 0u, {0u, 7u, 7u, 7u},
        UINT32_C(0xfebc0000), 0u, 0u,
        UINT32_C(0xfebd0000), 0u, 0u
    };
    fake_mmio_backend backend = {0};
    dak_mmio_ops mmio_ops = {&backend, fake_mmio_map, fake_mmio_unmap};
    dak_mmio_manager manager;
    dak_dma_manager dma_manager;
    dak_pci_config_ops config_ops = {
        &mock, mock_read32, DAK_PCI_CONFIG_SPACE_SIZE, 0u, mock_write32
    };

    store_mmio32(&backend, 0x00u, UINT32_C(0x01000040));
    store_mmio32(&backend, 0x04u, UINT32_C(0x04000820));
    store_mmio32(&backend, 0x14u, UINT32_C(0x0000fff0)); /* invalid DBOFF */
    store_mmio32(&backend, 0x18u, UINT32_C(0x00002000));
    store_mmio32(&backend, 0x44u, 1u);

    dak_mmio_manager_init(&manager, &mmio_ops);
    dak_dma_manager_init(&dma_manager, NULL, 0, 0);
    duck_device_registry_init(&devices);
    CHECK(duck_native_pci_runtime_init(
        &runtime, &devices, &config_ops, &manager, &dma_manager) == DUCK_NATIVE_PCI_OK);
    CHECK(runtime.binding.discovered == 3u);
    CHECK(runtime.binding.bound == 1u);
    CHECK(runtime.binding.unbound == 0u);
    CHECK(runtime.binding.failed == 2u);
    CHECK(runtime.xhci.count == 0u);
    CHECK(backend.maps == 1u);
    CHECK(backend.unmaps == 1u);
    CHECK(manager.count == 0u);

    const duck_device_record *xhci =
        duck_device_registry_find(&devices, "pci-00:03.0");
    CHECK(xhci != NULL);
    CHECK(xhci->state == DUCK_DEVICE_DEGRADED);
    CHECK(xhci->driver_id[0] == '\\0');
    return 1;
}

int main(void)
{
    if (!test_pci_binding() || !test_xhci_probe_failure_unmaps_mmio()) return 1;
    puts("Duck native PCI binding tests passed");
    return 0;
}
