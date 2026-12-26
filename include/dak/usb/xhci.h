#ifndef DAK_USB_XHCI_H
#define DAK_USB_XHCI_H

#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_XHCI_TRB_BYTES 16U
#define DAK_XHCI_RING_MAX_TRBS 256U
#define DAK_XHCI_MAX_SCRATCHPADS 64U
#define DAK_XHCI_EVENT_QUEUE_CAPACITY 64U
#define DAK_XHCI_DMA_BLOCKS 72U

typedef enum dak_xhci_status {
    DAK_XHCI_OK = 0,
    DAK_XHCI_INVALID_ARGUMENT = 1,
    DAK_XHCI_INVALID_REGISTER_WINDOW = 2,
    DAK_XHCI_UNSUPPORTED_CONTROLLER = 3,
    DAK_XHCI_TIMEOUT = 4,
    DAK_XHCI_DMA_FAILURE = 5,
    DAK_XHCI_IRQ_FAILURE = 6,
    DAK_XHCI_RING_FULL = 7,
    DAK_XHCI_RING_EMPTY = 8,
    DAK_XHCI_CONTROLLER_STOPPED = 9,
    DAK_XHCI_BAD_EVENT = 10,
    DAK_XHCI_PORT_DISCONNECTED = 11,
    DAK_XHCI_PORT_RESET_FAILED = 12,
    DAK_XHCI_UNSUPPORTED_SCRATCHPADS = 13
} dak_xhci_status;

typedef struct dak_xhci_trb {
    uint64_t parameter;
    uint32_t status;
    uint32_t control;
} dak_xhci_trb;

typedef struct dak_xhci_ring {
    dak_xhci_trb *trbs;
    uint64_t dma_address;
    uint16_t capacity;
    uint16_t enqueue_index;
    uint16_t dequeue_index;
    uint16_t used;
    uint8_t producer_cycle;
    uint8_t consumer_cycle;
    uint8_t has_link_trb;
    uint8_t reserved;
} dak_xhci_ring;

typedef struct dak_xhci_dma_block {
    void *virtual_address;
    uint64_t device_address;
    size_t length;
    uint64_t token;
} dak_xhci_dma_block;

typedef int (*dak_xhci_dma_alloc_fn)(
    void *context, size_t length, size_t alignment, uint8_t address_bits,
    dak_xhci_dma_block *block);
typedef void (*dak_xhci_dma_free_fn)(void *context, dak_xhci_dma_block *block);
typedef void (*dak_xhci_irq_handler_fn)(void *handler_context);
typedef int (*dak_xhci_irq_install_fn)(
    void *context, dak_xhci_irq_handler_fn handler, void *handler_context,
    uint64_t *irq_token);
typedef int (*dak_xhci_irq_control_fn)(void *context, uint64_t irq_token);
typedef void (*dak_xhci_irq_remove_fn)(void *context, uint64_t irq_token);
typedef void (*dak_xhci_relax_fn)(void *context);

typedef struct dak_xhci_ops {
    void *context;
    dak_xhci_dma_alloc_fn dma_allocate;
    dak_xhci_dma_free_fn dma_release;
    dak_xhci_irq_install_fn irq_install;
    dak_xhci_irq_control_fn irq_enable;
    dak_xhci_irq_control_fn irq_disable;
    dak_xhci_irq_remove_fn irq_remove;
    dak_xhci_relax_fn relax;
} dak_xhci_ops;

typedef struct dak_xhci_erst_entry {
    uint64_t ring_segment_address;
    uint32_t ring_segment_size;
    uint32_t reserved;
} dak_xhci_erst_entry;

typedef struct dak_xhci_controller {
    volatile uint8_t *mmio;
    size_t mmio_length;
    dak_xhci_ops ops;
    dak_xhci_dma_block dcbaa_block;
    dak_xhci_dma_block command_block;
    dak_xhci_dma_block event_block;
    dak_xhci_dma_block erst_block;
    dak_xhci_dma_block scratchpad_array_block;
    dak_xhci_dma_block scratchpad_blocks[DAK_XHCI_MAX_SCRATCHPADS];
    uint64_t *dcbaa;
    dak_xhci_ring command_ring;
    dak_xhci_ring event_ring;
    dak_xhci_trb software_events[DAK_XHCI_EVENT_QUEUE_CAPACITY];
    _Atomic uint32_t software_event_write;
    _Atomic uint32_t software_event_read;
    uint64_t irq_token;
    uint64_t command_timeout_iterations;
    uint32_t capability_length;
    uint32_t doorbell_offset;
    uint32_t runtime_offset;
    uint32_t operational_offset;
    uint32_t scratchpad_count;
    uint16_t interface_version;
    uint8_t address_bits;
    uint8_t max_slots;
    uint8_t max_ports;
    uint8_t running;
    uint8_t irq_installed;
    uint8_t reserved[2];
} dak_xhci_controller;

/* Pure ring primitives; caller provides physically contiguous TRB memory. */
dak_xhci_status dak_xhci_ring_init(
    dak_xhci_ring *ring, dak_xhci_trb *trbs, uint64_t dma_address,
    uint16_t capacity, int command_ring);
dak_xhci_status dak_xhci_ring_push(
    dak_xhci_ring *ring, uint64_t parameter, uint32_t status,
    uint32_t control, uint64_t *trb_dma_address);
dak_xhci_status dak_xhci_event_ring_pop(
    dak_xhci_ring *ring, dak_xhci_trb *event_out);

/* MMIO controller bring-up and bounded port-level recovery. */
dak_xhci_status dak_xhci_controller_init(
    dak_xhci_controller *controller, volatile void *mmio,
    size_t mmio_length, const dak_xhci_ops *ops,
    uint64_t timeout_iterations);
dak_xhci_status dak_xhci_controller_start(dak_xhci_controller *controller);
dak_xhci_status dak_xhci_controller_stop(dak_xhci_controller *controller);
dak_xhci_status dak_xhci_command_submit(
    dak_xhci_controller *controller, uint64_t parameter,
    uint32_t status, uint32_t command_control,
    uint64_t *command_trb_dma);
dak_xhci_status dak_xhci_event_poll(
    dak_xhci_controller *controller, dak_xhci_trb *event_out);
dak_xhci_status dak_xhci_port_reset(
    dak_xhci_controller *controller, uint8_t port_number,
    uint64_t timeout_iterations, uint32_t *port_status_out);
void dak_xhci_irq_service(void *handler_context);
const char *dak_xhci_status_name(dak_xhci_status status);

#ifdef __cplusplus
}
#endif
#endif
