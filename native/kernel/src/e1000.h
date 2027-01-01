#ifndef DUCK_NATIVE_E1000_H
#define DUCK_NATIVE_E1000_H

#include <stddef.h>
#include <stdint.h>

#include "driver_platform.h"
#include "netstack.h"
#include "firewall.h"

#define DUCK_E1000_MAX_CONTROLLERS 4u
#define DUCK_E1000_RX_DESCRIPTORS 64u
#define DUCK_E1000_TX_DESCRIPTORS 64u
#define DUCK_E1000_BUFFER_BYTES 2048u

typedef enum duck_e1000_state {
    DUCK_E1000_INVALID = 0,
    DUCK_E1000_READY = 1
} duck_e1000_state;

typedef struct duck_e1000_rx_descriptor {
    uint64_t address;
    uint16_t length;
    uint16_t checksum;
    uint8_t status;
    uint8_t errors;
    uint16_t special;
} __attribute__((packed)) duck_e1000_rx_descriptor;

typedef struct duck_e1000_tx_descriptor {
    uint64_t address;
    uint16_t length;
    uint8_t checksum_offset;
    uint8_t command;
    uint8_t status;
    uint8_t checksum_start;
    uint16_t special;
} __attribute__((packed)) duck_e1000_tx_descriptor;

typedef struct duck_e1000_controller {
    uint64_t owner_id;
    uint64_t mmio_lease_id;
    uint64_t rx_ring_allocation_id;
    uint64_t tx_ring_allocation_id;
    uint64_t rx_buffer_allocation_id;
    uint64_t tx_buffer_allocation_id;
    uint64_t rx_ring_device_address;
    uint64_t tx_ring_device_address;
    uint64_t rx_buffer_device_address;
    uint64_t tx_buffer_device_address;
    size_t mmio_length;
    volatile uint8_t *registers;
    duck_e1000_rx_descriptor *rx_ring;
    duck_e1000_tx_descriptor *tx_ring;
    uint8_t *rx_buffers;
    uint8_t *tx_buffers;
    size_t rx_index;
    size_t tx_index;
    uint8_t mac_address[6];
    uint8_t state;
    uint8_t reserved;
} duck_e1000_controller;

typedef struct duck_e1000_runtime {
    duck_native_pci_driver_platform *platform;
    dak_net_firewall *firewall;
    size_t count;
    duck_e1000_controller controllers[DUCK_E1000_MAX_CONTROLLERS];
} duck_e1000_runtime;

typedef int (*duck_e1000_receive_fn)(
    void *context, const uint8_t *frame, size_t frame_length);

void duck_e1000_runtime_init(
    duck_e1000_runtime *runtime,
    duck_native_pci_driver_platform *platform);
int duck_e1000_runtime_attach_firewall(
    duck_e1000_runtime *runtime, dak_net_firewall *firewall);

dak_driver_status duck_e1000_register_driver(dak_driver_registry *registry);

int duck_e1000_send(
    duck_e1000_runtime *runtime, size_t controller_index,
    const void *frame, size_t frame_length);

size_t duck_e1000_poll_receive(
    duck_e1000_runtime *runtime, size_t controller_index,
    duck_e1000_receive_fn receive, void *context, size_t budget);

#endif
