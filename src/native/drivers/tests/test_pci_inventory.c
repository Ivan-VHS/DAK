#include "dak/drivers/pci_inventory.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

typedef struct fake_function {
    uint8_t bus;
    uint8_t device;
    uint8_t function;
    bool occupied;
    uint32_t registers[1024];
} fake_function;

typedef struct fake_config {
    fake_function functions[8];
    size_t count;
    bool fail_reads;
} fake_config;

static fake_function *fake_add(fake_config *config,
                               uint8_t bus, uint8_t device, uint8_t function,
                               uint16_t vendor, uint16_t product,
                               uint8_t class_code, uint8_t subclass,
                               uint8_t header_type)
{
    fake_function *entry = &config->functions[config->count++];
    memset(entry, 0, sizeof(*entry));
    entry->bus = bus;
    entry->device = device;
    entry->function = function;
    entry->occupied = true;
    entry->registers[0] = (uint32_t)vendor | ((uint32_t)product << 16u);
    entry->registers[2] = ((uint32_t)class_code << 24u) |
        ((uint32_t)subclass << 16u);
    entry->registers[3] = (uint32_t)header_type << 16u;
    entry->registers[13] = 0u;
    entry->registers[15] = 0u;
    return entry;
}

static dak_pci_status fake_read_config(
    void *context,
    uint16_t segment,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value)
{
    fake_config *config = (fake_config *)context;
    if (config == NULL || value == NULL || segment != 0u ||
        device >= 32u || function >= 8u || (offset & 3u) != 0u ||
        offset > 4092u) return DAK_PCI_INVALID_ARGUMENT;
    if (config->fail_reads) return DAK_PCI_PROVIDER_ERROR;
    for (size_t i = 0u; i < config->count; ++i) {
        const fake_function *entry = &config->functions[i];
        if (entry->occupied && entry->bus == bus &&
            entry->device == device && entry->function == function) {
            *value = entry->registers[offset / 4u];
            return DAK_PCI_OK;
        }
    }
    *value = UINT32_MAX;
    return DAK_PCI_OK;
}

static void make_platform(fake_config *config)
{
    fake_function *host;
    fake_function *bridge;
    fake_function *gpu;
    fake_function *multi0;
    fake_function *multi1;

    memset(config, 0, sizeof(*config));
    host = fake_add(config, 0u, 0u, 0u, 0x8086u, 0x1234u, 0x06u, 0x00u, 0u);
    host->registers[0x10u / 4u] = UINT32_C(0xFEBF0000);

    bridge = fake_add(config, 0u, 1u, 0u, 0x1b36u, 0x0001u, 0x06u, 0x04u, 1u);
    bridge->registers[0x18u / 4u] =
        (UINT32_C(2) << 8u) | (UINT32_C(2) << 16u);
    bridge->registers[0x10u / 4u] = UINT32_C(0xD0000000);

    gpu = fake_add(config, 2u, 3u, 0u, 0x10deu, 0x1db6u, 0x03u, 0x00u, 0u);
    gpu->registers[1] = UINT32_C(0x00100000); /* status: capability list */
    gpu->registers[0x34u / 4u] = UINT32_C(0x40);
    gpu->registers[0x40u / 4u] = UINT32_C(0x00004810); /* PCIe -> 0x48 */
    gpu->registers[0x48u / 4u] = UINT32_C(0x00000005); /* MSI -> end */
    gpu->registers[0x100u / 4u] = UINT32_C(0x00010001); /* PCIe extended cap */

    multi0 = fake_add(config, 2u, 4u, 0u, 0x1234u, 0x1000u, 0x02u, 0x00u, 0x80u);
    multi0->registers[0x10u / 4u] = UINT32_C(0xF0000000);
    multi1 = fake_add(config, 2u, 4u, 1u, 0x1234u, 0x1001u, 0x02u, 0x80u, 0u);
    multi1->registers[0x10u / 4u] = UINT32_C(0xF1000000);
}

static int test_bridge_walk_and_function_inventory(void)
{
    fake_config config;
    dak_pci_inventory inventory;
    const dak_pci_device_v1 *gpu;

    make_platform(&config);
    CHECK(dak_pci_inventory_init(&inventory, fake_read_config, &config) == DAK_PCI_OK);
    CHECK(dak_pci_inventory_enumerate(&inventory, 0u, 0u) == DAK_PCI_OK);
    CHECK(inventory.buses_visited == 2u);
    CHECK(inventory.device_count == 5u);
    gpu = dak_pci_inventory_find(&inventory, 0x10deu, 0x1db6u);
    CHECK(gpu != NULL);
    CHECK(gpu->bus == 2u && gpu->device == 3u && gpu->function == 0u);
    CHECK(gpu->class_code == 0x03u && gpu->bar_count == 6u);
    CHECK(gpu->capability_count == 2u);
    CHECK(gpu->capabilities[0].id == 0x10u);
    CHECK(gpu->capabilities[1].id == 0x05u);
    CHECK(gpu->extended_capability_count == 1u);
    CHECK(gpu->extended_capabilities[0].id == 1u);
    CHECK(dak_pci_inventory_find(&inventory, 0x1234u, 0x1001u) != NULL);
    CHECK(dak_pci_inventory_find_class(&inventory, 0x02u, 0x00u) != NULL);
    CHECK(dak_pci_inventory_find(&inventory, 0xFFFFu, 0xFFFFu) == NULL);
    return 1;
}

static int test_capability_cycles_and_provider_errors_fail_closed(void)
{
    fake_config config;
    dak_pci_inventory inventory;
    fake_function *gpu;

    make_platform(&config);
    gpu = &config.functions[2];
    gpu->registers[0x48u / 4u] = UINT32_C(0x00004005); /* loops to 0x40 */
    CHECK(dak_pci_inventory_init(&inventory, fake_read_config, &config) == DAK_PCI_OK);
    CHECK(dak_pci_inventory_enumerate(&inventory, 0u, 0u) ==
          DAK_PCI_MALFORMED_CAPABILITY);
    CHECK(inventory.device_count == 0u);

    make_platform(&config);
    config.fail_reads = true;
    CHECK(dak_pci_inventory_init(&inventory, fake_read_config, &config) == DAK_PCI_OK);
    CHECK(dak_pci_inventory_enumerate(&inventory, 0u, 0u) ==
          DAK_PCI_PROVIDER_ERROR);
    CHECK(inventory.device_count == 0u);
    return 1;
}

static int test_invalid_arguments_and_header_types(void)
{
    fake_config config;
    dak_pci_inventory inventory;
    make_platform(&config);
    CHECK(dak_pci_inventory_init(&inventory, fake_read_config, &config) == DAK_PCI_OK);
    CHECK(dak_pci_inventory_enumerate(&inventory, 0u, 0u) == DAK_PCI_OK);
    CHECK(dak_pci_inventory_enumerate(NULL, 0u, 0u) == DAK_PCI_INVALID_ARGUMENT);
    CHECK(dak_pci_inventory_init(&inventory, NULL, NULL) == DAK_PCI_INVALID_ARGUMENT);
    CHECK(dak_pci_inventory_find(NULL, 1u, 1u) == NULL);
    return 1;
}

int main(void)
{
    if (!test_bridge_walk_and_function_inventory() ||
        !test_capability_cycles_and_provider_errors_fail_closed() ||
        !test_invalid_arguments_and_header_types()) {
        return 1;
    }
    (void)puts("Duck PCI inventory tests passed");
    return 0;
}
