#ifndef DUCK_XHCI_H
#define DUCK_XHCI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_XHCI_TRB_BYTES 16u
#define DUCK_XHCI_TRB_CYCLE UINT32_C(0x00000001)
#define DUCK_XHCI_TRB_TOGGLE_CYCLE UINT32_C(0x00000002)
#define DUCK_XHCI_TRB_TYPE_SHIFT 10u
#define DUCK_XHCI_TRB_TYPE_LINK 6u
#define DUCK_XHCI_MAX_RING_ENTRIES 4096u

typedef struct duck_xhci_trb {
    uint64_t parameter;
    uint32_t status;
    uint32_t control;
} duck_xhci_trb;

typedef struct duck_xhci_ring {
    duck_xhci_trb *entries;
    uint64_t dma_address;
    uint32_t entry_count;
    uint32_t enqueue_index;
    uint32_t dequeue_index;
    uint32_t used;
    uint8_t producer_cycle;
    uint8_t consumer_cycle;
    uint8_t event_ring;
    uint8_t initialized;
} duck_xhci_ring;

typedef enum duck_xhci_status {
    DUCK_XHCI_OK = 0,
    DUCK_XHCI_INVALID_ARGUMENT = 1,
    DUCK_XHCI_INVALID_RING = 2,
    DUCK_XHCI_FULL = 3,
    DUCK_XHCI_EMPTY = 4
} duck_xhci_status;

duck_xhci_status duck_xhci_ring_init(
    duck_xhci_ring *ring, duck_xhci_trb *entries,
    uint32_t entry_count, uint64_t dma_address, int event_ring
);
duck_xhci_status duck_xhci_ring_push(
    duck_xhci_ring *ring, uint64_t parameter,
    uint32_t status, uint32_t control
);
duck_xhci_status duck_xhci_event_pop(
    duck_xhci_ring *ring, duck_xhci_trb *event
);
int duck_xhci_ring_invariants_valid(const duck_xhci_ring *ring);

#ifdef __cplusplus
}
#endif

#endif
