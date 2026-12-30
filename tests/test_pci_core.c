#include "pci.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

typedef struct mock_pci {
    uint32_t config[2][32][8][1024];
    uint32_t reads;
} mock_pci;

static uint32_t make_identity(uint16_t vendor, uint16_t device) {
    return (uint32_t)vendor | ((uint32_t)device << 16u);
}

static void set_dword(mock_pci *mock, uint8_t bus, uint8_t device,
                      uint8_t function, uint16_t offset, uint32_t value) {
    mock->config[bus][device][function][offset / 4u] = value;
}

static int mock_read32(void *context, uint8_t bus, uint8_t device,
                       uint8_t function, uint16_t offset, uint32_t *value) {
    mock_pci *mock = (mock_pci *)context;
    ++mock->reads;
    if (bus >= 2u || offset > 0xffcu || (offset & 3u) != 0u ||
        device >= 32u || function >= 8u) {
        *value = UINT32_MAX;
        return 1;
    }
    *value = mock->config[bus][device][function][offset / 4u];
    return 1;
}

static void add_function(mock_pci *mock, uint8_t bus, uint8_t device,
                         uint8_t function, uint16_t vendor, uint16_t product,
                         uint8_t class_code, uint8_t subclass,
                         uint8_t header_type) {
    set_dword(mock, bus, device, function, 0x00u,
              make_identity(vendor, product));
    set_dword(mock, bus, device, function, 0x04u, 0u);
    set_dword(mock, bus, device, function, 0x34u, 0u);
    set_dword(mock, bus, device, function, 0x08u,
              ((uint32_t)class_code << 24u) |
              ((uint32_t)subclass << 16u) | UINT32_C(0x00000100));
    set_dword(mock, bus, device, function, 0x0cu,
              (uint32_t)header_type << 16u);
    set_dword(mock, bus, device, function, 0x3cu, UINT32_C(0x00000105));
    set_dword(mock, bus, device, function, 0x2cu,
              make_identity(0x1af4u, 0x0001u));
    for (uint8_t index = 0u; index < 6u; ++index) {
        set_dword(mock, bus, device, function,
                  (uint8_t)(0x10u + index * 4u), 0u);
    }
}

static int test_enumeration_and_bridge_binding(void) {
    static mock_pci mock;
    dak_pci_config_ops ops = {
        &mock, mock_read32, DAK_PCI_EXTENDED_CONFIG_SPACE_SIZE, 0u, NULL
    };
    dak_pci_function functions[8];
    dak_driver_registry registry;
    dak_pci_binding_summary summary;
    size_t count = 0u;

    for (size_t b = 0u; b < 2u; ++b)
        for (size_t d = 0u; d < 32u; ++d)
            for (size_t f = 0u; f < 8u; ++f)
                for (size_t r = 0u; r < 1024u; ++r)
                    mock.config[b][d][f][r] = UINT32_MAX;

    add_function(&mock, 0u, 0u, 0u, 0x8086u, 0x29c0u, 0x06u, 0x00u, 0x00u);
    add_function(&mock, 0u, 1u, 0u, 0x1b36u, 0x000cu, 0x06u, 0x04u, 0x01u);
    set_dword(&mock, 0u, 1u, 0u, 0x18u, UINT32_C(0x00010100));
    set_dword(&mock, 0u, 1u, 0u, 0x04u, (UINT32_C(1) << 20u));
    set_dword(&mock, 0u, 1u, 0u, 0x34u, UINT32_C(0x40));
    set_dword(&mock, 0u, 1u, 0u, 0x40u, UINT32_C(0x00400010));
    add_function(&mock, 1u, 0u, 0u, 0x1af4u, 0x1000u, 0x02u, 0x00u, 0x00u);
    set_dword(&mock, 1u, 0u, 0u, 0x04u, (UINT32_C(1) << 20u));
    set_dword(&mock, 1u, 0u, 0u, 0x34u, UINT32_C(0x50));
    set_dword(&mock, 1u, 0u, 0u, 0x50u, UINT32_C(0x00000010));
    set_dword(&mock, 1u, 0u, 0u, 0x100u,
              UINT32_C(0x00010001));
    add_function(&mock, 0u, 2u, 0u, 0x1234u, 0x1111u, 0x03u, 0x00u, 0x80u);
    add_function(&mock, 0u, 2u, 1u, 0x1234u, 0x2222u, 0x04u, 0x01u, 0x00u);

    CHECK(dak_pci_enumerate(&ops, functions, 8u, &count) == DAK_PCI_OK);
    CHECK(count == 5u);
    CHECK(functions[0].device.id.vendor == 0x8086u);
    CHECK(functions[1].device.id.class_code == 0x06u);
    CHECK(functions[1].primary_bus == 0u);
    CHECK(functions[1].secondary_bus == 1u);
    CHECK(functions[1].subordinate_bus == 1u);
    CHECK(functions[1].pcie_present == 1u);
    CHECK(functions[1].pcie_capability_offset == 0x40u);
    CHECK(functions[1].pcie_device_type == 4u);
    CHECK(functions[2].bus == 0u);
    CHECK(functions[2].function == 0u);
    CHECK(functions[3].bus == 0u);
    CHECK(functions[3].function == 1u);
    CHECK(functions[2].device.id.device == 0x1111u);
    CHECK(functions[3].device.id.device == 0x2222u);
    CHECK(functions[4].bus == 1u);
    CHECK(functions[4].pcie_present == 1u);
    CHECK(functions[4].pcie_device_type == 0u);
    CHECK(functions[4].pcie_extended_capability_count == 1u);
    CHECK(functions[4].pcie_extended_capability_ids[0] == 1u);
    CHECK(mock.reads > 0u);

    dak_driver_registry_init(&registry);
    CHECK(dak_pci_register_builtin_drivers(&registry) == DAK_DRIVER_OK);
    CHECK(dak_pci_bind_all(&registry, functions, count, &summary) == DAK_PCI_OK);
    CHECK(summary.discovered == 5u);
    CHECK(summary.bound == 1u);
    CHECK(summary.unbound == 4u);
    CHECK(summary.failed == 0u);
    CHECK(functions[1].bridge_topology_valid == 1u);
    return 1;
}

static int test_capacity_and_invalid_arguments(void) {
    static mock_pci mock;
    dak_pci_config_ops ops = { &mock, mock_read32, DAK_PCI_CONFIG_SPACE_SIZE, 0u, NULL };
    dak_pci_function functions[1];
    size_t count = 99u;
    for (size_t b = 0u; b < 2u; ++b)
        for (size_t d = 0u; d < 32u; ++d)
            for (size_t f = 0u; f < 8u; ++f)
                for (size_t r = 0u; r < 64u; ++r)
                    mock.config[b][d][f][r] = UINT32_MAX;
    add_function(&mock, 0u, 0u, 0u, 0x1234u, 0x0001u, 0x02u, 0x00u, 0x00u);
    add_function(&mock, 0u, 1u, 0u, 0x1234u, 0x0002u, 0x02u, 0x00u, 0x00u);
    CHECK(dak_pci_enumerate(&ops, functions, 1u, &count) == DAK_PCI_CAPACITY);
    CHECK(count == 1u);
    CHECK(dak_pci_enumerate(NULL, functions, 1u, &count) ==
          DAK_PCI_INVALID_ARGUMENT);
    CHECK(dak_pci_enumerate(&ops, NULL, 1u, &count) ==
          DAK_PCI_INVALID_ARGUMENT);
    return 1;
}

static int test_bar_decoding(void) {
    static mock_pci mock;
    dak_pci_config_ops ops = { &mock, mock_read32, DAK_PCI_CONFIG_SPACE_SIZE, 0u, NULL };
    dak_pci_function functions[2];
    size_t count = 0u;
    for (size_t b = 0u; b < 2u; ++b)
        for (size_t d = 0u; d < 32u; ++d)
            for (size_t f = 0u; f < 8u; ++f)
                for (size_t r = 0u; r < 64u; ++r)
                    mock.config[b][d][f][r] = UINT32_MAX;
    add_function(&mock, 0u, 0u, 0u, 0x8086u, 0x100eu, 0x02u, 0x00u, 0x00u);
    set_dword(&mock, 0u, 0u, 0u, 0x10u, UINT32_C(0xfebc000c));
    set_dword(&mock, 0u, 0u, 0u, 0x14u, UINT32_C(0x00000001));
    set_dword(&mock, 0u, 0u, 0u, 0x18u, UINT32_C(0x0000c001));
    CHECK(dak_pci_enumerate(&ops, functions, 2u, &count) == DAK_PCI_OK);
    CHECK(count == 1u);
    CHECK(functions[0].bars[0].type == DAK_PCI_BAR_MEMORY64);
    CHECK(functions[0].bars[0].base == UINT64_C(0x00000001febc0000));
    CHECK(functions[0].bars[0].assigned == 1u);
    CHECK(functions[0].bars[0].consumes_next == 1u);
    CHECK(functions[0].bars[2].type == DAK_PCI_BAR_IO);
    CHECK(functions[0].bars[2].base == UINT64_C(0xc000));
    CHECK((functions[0].device.capabilities & DAK_DEVICE_CAP_MMIO) != 0u);
    return 1;
}

int main(void) {
    if (!test_enumeration_and_bridge_binding() ||
        !test_capacity_and_invalid_arguments() ||
        !test_bar_decoding()) return 1;
    puts("DAK PCI enumeration tests passed");
    return 0;
}
