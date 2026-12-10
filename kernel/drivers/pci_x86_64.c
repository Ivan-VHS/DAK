#include "pci.h"

#define PCI_CONFIG_ADDRESS 0x0cf8u
#define PCI_CONFIG_DATA 0x0cfcu

static uint32_t config_address(
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset
) {
    return UINT32_C(0x80000000) |
        ((uint32_t)bus << 16u) |
        ((uint32_t)device << 11u) |
        ((uint32_t)function << 8u) |
        ((uint32_t)offset & UINT32_C(0xfc));
}

static int x86_64_read32(
    void *context,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
) {
    uint32_t address;
    uint32_t result;
    (void)context;
    if (value == NULL || device >= 32u || function >= 8u ||
        offset > 0xfcu || (offset & 3u) != 0u) return 0;

    address = config_address(bus, device, function, offset);
    __asm__ volatile ("outl %0, %1" : : "a"(address), "Nd"((uint16_t)PCI_CONFIG_ADDRESS));
    __asm__ volatile ("inl %1, %0" : "=a"(result) : "Nd"((uint16_t)PCI_CONFIG_DATA));
    *value = result;
    return 1;
}

void dak_pci_x86_64_config_ops(dak_pci_config_ops *ops) {
    if (ops == NULL) return;
    ops->context = NULL;
    ops->read32 = x86_64_read32;
}
