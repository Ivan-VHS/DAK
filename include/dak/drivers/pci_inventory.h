#ifndef DAK_PCI_INVENTORY_H
#define DAK_PCI_INVENTORY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PCI_INVENTORY_ABI 1u
#define DAK_PCI_MAX_BUSES 256u
#define DAK_PCI_MAX_DEVICES 512u
#define DAK_PCI_MAX_BARS 6u
#define DAK_PCI_MAX_CAPABILITIES 48u
#define DAK_PCI_MAX_EXTENDED_CAPABILITIES 64u
#define DAK_PCI_VENDOR_ABSENT UINT16_C(0xFFFF)

typedef enum dak_pci_status {
    DAK_PCI_OK = 0,
    DAK_PCI_INVALID_ARGUMENT = 1,
    DAK_PCI_PROVIDER_ERROR = 2,
    DAK_PCI_CAPACITY = 3,
    DAK_PCI_MALFORMED_CAPABILITY = 4,
    DAK_PCI_INVALID_CONFIG = 5
} dak_pci_status;

typedef dak_pci_status (*dak_pci_read_config32_fn)(
    void *context,
    uint16_t segment,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
);

typedef struct dak_pci_capability_v1 {
    uint8_t id;
    uint8_t offset;
} dak_pci_capability_v1;

typedef struct dak_pci_extended_capability_v1 {
    uint16_t id;
    uint16_t offset;
} dak_pci_extended_capability_v1;

typedef struct dak_pci_device_v1 {
    uint16_t segment;
    uint8_t bus;
    uint8_t device;
    uint8_t function;
    uint8_t header_type;
    uint8_t revision;
    uint8_t programming_interface;
    uint8_t subclass;
    uint8_t class_code;
    uint8_t interrupt_line;
    uint8_t interrupt_pin;
    uint16_t vendor_id;
    uint16_t device_id;
    uint16_t subsystem_vendor_id;
    uint16_t subsystem_id;
    uint32_t bars[DAK_PCI_MAX_BARS];
    uint8_t bar_count;
    dak_pci_capability_v1 capabilities[DAK_PCI_MAX_CAPABILITIES];
    uint8_t capability_count;
    dak_pci_extended_capability_v1 extended_capabilities[DAK_PCI_MAX_EXTENDED_CAPABILITIES];
    uint8_t extended_capability_count;
    bool multifunction;
} dak_pci_device_v1;

typedef struct dak_pci_inventory {
    dak_pci_device_v1 devices[DAK_PCI_MAX_DEVICES];
    size_t device_count;
    uint32_t buses_visited;
    uint32_t generation;
    dak_pci_read_config32_fn read_config32;
    void *provider_context;
    bool initialized;
} dak_pci_inventory;

dak_pci_status dak_pci_inventory_init(
    dak_pci_inventory *inventory,
    dak_pci_read_config32_fn read_config32,
    void *provider_context
);

dak_pci_status dak_pci_inventory_enumerate(
    dak_pci_inventory *inventory,
    uint16_t segment,
    uint8_t root_bus
);

const dak_pci_device_v1 *dak_pci_inventory_find(
    const dak_pci_inventory *inventory,
    uint16_t vendor_id,
    uint16_t device_id
);

const dak_pci_device_v1 *dak_pci_inventory_find_class(
    const dak_pci_inventory *inventory,
    uint8_t class_code,
    uint8_t subclass
);

const char *dak_pci_status_name(dak_pci_status status);

#ifdef __cplusplus
}
#endif

#endif
