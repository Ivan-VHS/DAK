#ifndef DUCK_PCI_H
#define DUCK_PCI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_PCI_BAR_COUNT 6u
#define DUCK_PCI_MAX_FUNCTIONS 8u
#define DUCK_PCI_MAX_DEVICES 256u

typedef int (*duck_pci_read_config32_fn)(
    void *context, uint8_t bus, uint8_t device, uint8_t function,
    uint16_t offset, uint32_t *value
);

typedef struct duck_pci_config_ops {
    void *context;
    duck_pci_read_config32_fn read32;
} duck_pci_config_ops;

typedef struct duck_pci_device {
    uint8_t bus;
    uint8_t device;
    uint8_t function;
    uint8_t header_type;
    uint16_t vendor_id;
    uint16_t device_id;
    uint16_t command;
    uint16_t status;
    uint8_t revision_id;
    uint8_t programming_interface;
    uint8_t subclass;
    uint8_t class_code;
    uint8_t interrupt_line;
    uint8_t interrupt_pin;
    uint8_t bar_count;
    uint32_t bars[DUCK_PCI_BAR_COUNT];
} duck_pci_device;

typedef enum duck_pci_status {
    DUCK_PCI_OK = 0,
    DUCK_PCI_INVALID_ARGUMENT = 1,
    DUCK_PCI_IO_ERROR = 2,
    DUCK_PCI_CAPACITY_EXHAUSTED = 3
} duck_pci_status;

/*
 * Read-only, callback-driven PCI configuration scan. It performs no BAR sizing,
 * resource assignment, bus mastering, or driver binding. bus_last is inclusive.
 */
duck_pci_status duck_pci_scan(
    const duck_pci_config_ops *ops,
    uint8_t bus_first,
    uint8_t bus_last,
    duck_pci_device *devices,
    size_t capacity,
    size_t *device_count
);

const char *duck_pci_status_name(duck_pci_status status);

#ifdef __cplusplus
}
#endif

#endif
