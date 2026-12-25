#ifndef DUCK_NATIVE_XHCI_H
#define DUCK_NATIVE_XHCI_H

#include <stddef.h>
#include <stdint.h>

#include "hw_resources.h"
#include "pci.h"

#define DUCK_XHCI_MAX_CONTROLLERS 8u

typedef enum duck_xhci_state {
    DUCK_XHCI_INVALID = 0,
    DUCK_XHCI_CAPABILITIES_VALIDATED = 1,
    DUCK_XHCI_HALTED = 2,
    DUCK_XHCI_RUNNING_UNMANAGED = 3
} duck_xhci_state;

typedef struct duck_xhci_controller {
    uint64_t owner_id;
    uint64_t mmio_lease_id;
    uint64_t bar_physical;
    size_t bar_length;
    volatile uint8_t *registers;
    uint16_t interface_version;
    uint8_t capability_length;
    uint8_t max_slots;
    uint16_t max_interrupters;
    uint8_t max_ports;
    uint32_t doorbell_offset;
    uint32_t runtime_offset;
    uint32_t operational_offset;
    uint32_t usb_status;
    duck_xhci_state state;
} duck_xhci_controller;

typedef struct duck_xhci_runtime {
    dak_mmio_manager *mmio_manager;
    size_t count;
    duck_xhci_controller controllers[DUCK_XHCI_MAX_CONTROLLERS];
} duck_xhci_runtime;

void duck_xhci_runtime_init(duck_xhci_runtime *runtime,
                            dak_mmio_manager *mmio_manager);
dak_driver_status duck_xhci_register_driver(dak_driver_registry *registry);

#endif
