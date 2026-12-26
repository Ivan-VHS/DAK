#ifndef DAK_XHCI_RING_H
#define DAK_XHCI_RING_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_XHCI_TRB_BYTES 16u
#define DAK_XHCI_RING_MIN_TRBS 4u
#define DAK_XHCI_RING_MAX_TRBS 256u
#define DAK_XHCI_TRB_TYPE_SHIFT 10u
#define DAK_XHCI_TRB_TYPE_MASK (UINT32_C(0x3f) << DAK_XHCI_TRB_TYPE_SHIFT)
#define DAK_XHCI_TRB_CYCLE UINT32_C(0x1)
#define DAK_XHCI_LINK_TRB_TYPE 6u
#define DAK_XHCI_LINK_TOGGLE_CYCLE (UINT32_C(1) << 1u)

typedef struct dak_xhci_trb {
    uint64_t parameter;
    uint32_t status;
    uint32_t control;
} dak_xhci_trb;

typedef enum dak_xhci_ring_status {
    DAK_XHCI_RING_OK = 0,
    DAK_XHCI_RING_EMPTY,
    DAK_XHCI_RING_FULL,
    DAK_XHCI_RING_INVALID_ARGUMENT,
    DAK_XHCI_RING_NOT_INITIALIZED
} dak_xhci_ring_status;

typedef struct dak_xhci_producer_ring {
    dak_xhci_trb *trbs;
    uint64_t dma_base;
    uint16_t trb_count;
    uint16_t producer_index;
    uint16_t outstanding_trbs;
    uint8_t cycle_state;
    uint8_t initialized;
} dak_xhci_producer_ring;

typedef struct dak_xhci_event_ring {
    dak_xhci_trb *trbs;
    uint64_t dma_base;
    uint16_t trb_count;
    uint16_t consumer_index;
    uint8_t cycle_state;
    uint8_t initialized;
} dak_xhci_event_ring;

#if defined(__cplusplus)
static_assert(sizeof(dak_xhci_trb) == DAK_XHCI_TRB_BYTES,
              "xHCI TRBs must be exactly 16 bytes");
#else
_Static_assert(sizeof(dak_xhci_trb) == DAK_XHCI_TRB_BYTES,
               "xHCI TRBs must be exactly 16 bytes");
#endif

/*
 * Initializes a single-segment command/transfer producer ring.
 *
 * `trbs` must refer to at least 16-byte-aligned, DMA-coherent memory owned
 * by the caller, and `dma_base` must be the matching device-visible address.
 * Non-coherent platforms must perform their required cache synchronization
 * outside this helper. The final TRB is reserved for the Link TRB, so usable
 * capacity is trb_count - 1.
 *
 * This helper does not allocate/map DMA memory, program controller registers,
 * enable bus mastering, or ring a doorbell. Callers serialize producers and
 * reclaim only TRBs that the matching completion path has retired.
 */
dak_xhci_ring_status dak_xhci_producer_ring_init(
    dak_xhci_producer_ring *ring,
    dak_xhci_trb *trbs,
    uint16_t trb_count,
    uint64_t dma_base
);

/* Publishes one caller-prepared command/transfer TRB and returns its DMA address. */
dak_xhci_ring_status dak_xhci_producer_ring_submit(
    dak_xhci_producer_ring *ring,
    uint64_t parameter,
    uint32_t status,
    uint32_t control_without_cycle,
    uint64_t *out_trb_dma_address
);

/* Reclaims completed TRBs in submission order; over-reclaim is rejected. */
dak_xhci_ring_status dak_xhci_producer_ring_reclaim(
    dak_xhci_producer_ring *ring,
    uint16_t completed_trbs
);

/* Initializes a single-segment event ring; all entries are initially empty. */
dak_xhci_ring_status dak_xhci_event_ring_init(
    dak_xhci_event_ring *ring,
    dak_xhci_trb *trbs,
    uint16_t trb_count,
    uint64_t dma_base
);

/*
 * Reads one event if its Cycle bit matches the consumer phase. Returns EMPTY
 * when hardware has not published the next event. `out_event` must not point
 * into the ring storage.
 */
dak_xhci_ring_status dak_xhci_event_ring_pop(
    dak_xhci_event_ring *ring,
    dak_xhci_trb *out_event
);

/* Device-visible address of the next event slot, suitable for ERDP composition. */
dak_xhci_ring_status dak_xhci_event_ring_dequeue_address(
    const dak_xhci_event_ring *ring,
    uint64_t *out_dma_address
);

const char *dak_xhci_ring_status_name(dak_xhci_ring_status status);

#ifdef __cplusplus
}
#endif

#endif
