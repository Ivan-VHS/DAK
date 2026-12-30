#include "duck_pci_legacy.h"
#include "duck_port_io.h"

#define PCI_CONFIG_ADDRESS_PORT 0x0cf8u
#define PCI_CONFIG_DATA_PORT 0x0cfcu

int duck_pci_legacy_read32(
    void *context,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
)
{
    uint32_t address;
    (void)context;
    if (value == NULL || device >= 32u || function >= 8u ||
        offset > 0xfcu || (offset & 3u) != 0u) return 0;

    address = UINT32_C(0x80000000) |
        ((uint32_t)bus << 16u) |
        ((uint32_t)device << 11u) |
        ((uint32_t)function << 8u) |
        ((uint32_t)offset & UINT32_C(0xfc));
    duck_x86_out32(PCI_CONFIG_ADDRESS_PORT, address);
    *value = duck_x86_in32(PCI_CONFIG_DATA_PORT);
    return 1;
}

void duck_pci_legacy_configure(duck_pci_config_ops *ops)
{
    if (ops == NULL) return;
    ops->context = NULL;
    ops->read32 = duck_pci_legacy_read32;
}
