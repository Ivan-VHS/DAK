#include "xhci_ring.h"

#include <stdatomic.h>
#include <stddef.h>
#include <string.h>

static int is_power_of_two(uint16_t value) {
    return value != 0u && (value & (uint16_t)(value - 1u)) == 0u;
}

static int ring_storage_valid(
    const dak_xhci_trb *trbs,
    uint16_t trb_count,
    uint64_t dma_base,
    uint64_t *out_bytes
) {
    const uint64_t bytes = (uint64_t)trb_count * DAK_XHCI_TRB_BYTES;

    if (trbs == NULL || trb_count < DAK_XHCI_RING_MIN_TRBS ||
        trb_count > DAK_XHCI_RING_MAX_TRBS || !is_power_of_two(trb_count) ||
        dma_base == 0u || (dma_base & UINT64_C(63)) != 0u ||
        dma_base > UINT64_MAX - bytes) {
        return 0;
    }
    if (((uintptr_t)trbs & (uintptr_t)UINT64_C(15)) != 0u) return 0;
    *out_bytes = bytes;
    return 1;
}

static int producer_state_valid(const dak_xhci_producer_ring *ring) {
    const uint16_t usable_count = ring != NULL && ring->trb_count != 0u
        ? (uint16_t)(ring->trb_count - 1u) : 0u;
    return ring != NULL && ring->initialized != 0u && ring->trbs != NULL &&
        ring->trb_count >= DAK_XHCI_RING_MIN_TRBS &&
        ring->trb_count <= DAK_XHCI_RING_MAX_TRBS &&
        is_power_of_two(ring->trb_count) &&
        ring->producer_index <= usable_count &&
        ring->outstanding_trbs <= usable_count && ring->cycle_state <= 1u;
}

static int event_state_valid(const dak_xhci_event_ring *ring) {
    return ring != NULL && ring->initialized != 0u && ring->trbs != NULL &&
        ring->trb_count >= DAK_XHCI_RING_MIN_TRBS &&
        ring->trb_count <= DAK_XHCI_RING_MAX_TRBS &&
        is_power_of_two(ring->trb_count) &&
        ring->consumer_index < ring->trb_count && ring->cycle_state <= 1u;
}

static uint32_t link_control(uint8_t cycle_state) {
    return ((uint32_t)DAK_XHCI_LINK_TRB_TYPE << DAK_XHCI_TRB_TYPE_SHIFT) |
        DAK_XHCI_LINK_TOGGLE_CYCLE |
        (cycle_state != 0u ? DAK_XHCI_TRB_CYCLE : 0u);
}

static void publish_trb(
    dak_xhci_trb *target,
    uint64_t parameter,
    uint32_t status,
    uint32_t control,
    uint8_t cycle_state
) {
    const uint32_t final_control =
        (control & ~DAK_XHCI_TRB_CYCLE) |
        (cycle_state != 0u ? DAK_XHCI_TRB_CYCLE : 0u);
    const uint32_t hidden_control =
        (final_control & ~DAK_XHCI_TRB_CYCLE) |
        (cycle_state == 0u ? DAK_XHCI_TRB_CYCLE : 0u);

    /* Keep the slot owned by the opposite phase until its payload is visible. */
    target->control = hidden_control;
    target->parameter = parameter;
    target->status = status;
    atomic_thread_fence(memory_order_release);
    target->control = final_control;
    atomic_thread_fence(memory_order_release);
}

static void publish_link(dak_xhci_producer_ring *ring) {
    dak_xhci_trb *link = &ring->trbs[ring->trb_count - 1u];
    publish_trb(
        link,
        ring->dma_base,
        0u,
        link_control(ring->cycle_state),
        ring->cycle_state
    );
}

dak_xhci_ring_status dak_xhci_producer_ring_init(
    dak_xhci_producer_ring *ring,
    dak_xhci_trb *trbs,
    uint16_t trb_count,
    uint64_t dma_base
) {
    uint64_t bytes = 0u;

    if (ring == NULL || !ring_storage_valid(trbs, trb_count, dma_base, &bytes))
        return DAK_XHCI_RING_INVALID_ARGUMENT;

    (void)bytes;
    memset(trbs, 0, (size_t)trb_count * sizeof(*trbs));
    ring->trbs = trbs;
    ring->dma_base = dma_base;
    ring->trb_count = trb_count;
    ring->producer_index = 0u;
    ring->outstanding_trbs = 0u;
    ring->cycle_state = 1u;
    ring->initialized = 1u;
    publish_link(ring);
    return DAK_XHCI_RING_OK;
}

dak_xhci_ring_status dak_xhci_producer_ring_submit(
    dak_xhci_producer_ring *ring,
    uint64_t parameter,
    uint32_t status,
    uint32_t control_without_cycle,
    uint64_t *out_trb_dma_address
) {
    uint32_t trb_type;
    uint64_t address;
    const uint16_t usable_count = ring != NULL && ring->trb_count != 0u
        ? (uint16_t)(ring->trb_count - 1u) : 0u;

    if (ring == NULL || out_trb_dma_address == NULL)
        return DAK_XHCI_RING_INVALID_ARGUMENT;
    if (ring->initialized == 0u || ring->trbs == NULL)
        return DAK_XHCI_RING_NOT_INITIALIZED;
    if (!producer_state_valid(ring)) return DAK_XHCI_RING_INVALID_ARGUMENT;
    if ((control_without_cycle & DAK_XHCI_TRB_CYCLE) != 0u)
        return DAK_XHCI_RING_INVALID_ARGUMENT;

    trb_type = (control_without_cycle & DAK_XHCI_TRB_TYPE_MASK) >>
        DAK_XHCI_TRB_TYPE_SHIFT;
    if (trb_type == 0u || trb_type == DAK_XHCI_LINK_TRB_TYPE)
        return DAK_XHCI_RING_INVALID_ARGUMENT;
    if (ring->outstanding_trbs >= usable_count)
        return DAK_XHCI_RING_FULL;

    if (ring->producer_index == usable_count) {
        publish_link(ring);
        ring->producer_index = 0u;
        ring->cycle_state ^= 1u;
    }

    address = ring->dma_base +
        (uint64_t)ring->producer_index * DAK_XHCI_TRB_BYTES;
    publish_trb(
        &ring->trbs[ring->producer_index],
        parameter,
        status,
        control_without_cycle,
        ring->cycle_state
    );
    ++ring->producer_index;
    ++ring->outstanding_trbs;
    *out_trb_dma_address = address;
    return DAK_XHCI_RING_OK;
}

dak_xhci_ring_status dak_xhci_producer_ring_reclaim(
    dak_xhci_producer_ring *ring,
    uint16_t completed_trbs
) {
    if (ring == NULL) return DAK_XHCI_RING_INVALID_ARGUMENT;
    if (ring->initialized == 0u) return DAK_XHCI_RING_NOT_INITIALIZED;
    if (!producer_state_valid(ring)) return DAK_XHCI_RING_INVALID_ARGUMENT;
    if (completed_trbs > ring->outstanding_trbs)
        return DAK_XHCI_RING_INVALID_ARGUMENT;
    ring->outstanding_trbs = (uint16_t)(ring->outstanding_trbs - completed_trbs);
    return DAK_XHCI_RING_OK;
}

dak_xhci_ring_status dak_xhci_event_ring_init(
    dak_xhci_event_ring *ring,
    dak_xhci_trb *trbs,
    uint16_t trb_count,
    uint64_t dma_base
) {
    uint64_t bytes = 0u;

    if (ring == NULL || !ring_storage_valid(trbs, trb_count, dma_base, &bytes))
        return DAK_XHCI_RING_INVALID_ARGUMENT;

    (void)bytes;
    memset(trbs, 0, (size_t)trb_count * sizeof(*trbs));
    ring->trbs = trbs;
    ring->dma_base = dma_base;
    ring->trb_count = trb_count;
    ring->consumer_index = 0u;
    ring->cycle_state = 1u;
    ring->initialized = 1u;
    return DAK_XHCI_RING_OK;
}

dak_xhci_ring_status dak_xhci_event_ring_pop(
    dak_xhci_event_ring *ring,
    dak_xhci_trb *out_event
) {
    const dak_xhci_trb *source;
    uint32_t control;

    if (ring == NULL || out_event == NULL)
        return DAK_XHCI_RING_INVALID_ARGUMENT;
    if (ring->initialized == 0u || ring->trbs == NULL)
        return DAK_XHCI_RING_NOT_INITIALIZED;
    if (!event_state_valid(ring)) return DAK_XHCI_RING_INVALID_ARGUMENT;
    {
        const uintptr_t output_address = (uintptr_t)out_event;
        const uintptr_t ring_address = (uintptr_t)ring->trbs;
        const uintptr_t ring_bytes =
            (uintptr_t)ring->trb_count * (uintptr_t)sizeof(*ring->trbs);
        if (ring_address > UINTPTR_MAX - ring_bytes ||
            (output_address >= ring_address &&
             output_address - ring_address < ring_bytes)) {
            return DAK_XHCI_RING_INVALID_ARGUMENT;
        }
    }

    source = &ring->trbs[ring->consumer_index];
    control = source->control;
    if ((control & DAK_XHCI_TRB_CYCLE) !=
        (ring->cycle_state != 0u ? DAK_XHCI_TRB_CYCLE : 0u)) {
        return DAK_XHCI_RING_EMPTY;
    }

    atomic_thread_fence(memory_order_acquire);
    out_event->parameter = source->parameter;
    out_event->status = source->status;
    out_event->control = control;

    ++ring->consumer_index;
    if (ring->consumer_index == ring->trb_count) {
        ring->consumer_index = 0u;
        ring->cycle_state ^= 1u;
    }
    return DAK_XHCI_RING_OK;
}

dak_xhci_ring_status dak_xhci_event_ring_dequeue_address(
    const dak_xhci_event_ring *ring,
    uint64_t *out_dma_address
) {
    if (ring == NULL || out_dma_address == NULL)
        return DAK_XHCI_RING_INVALID_ARGUMENT;
    if (ring->initialized == 0u || ring->trbs == NULL)
        return DAK_XHCI_RING_NOT_INITIALIZED;
    if (!event_state_valid(ring)) return DAK_XHCI_RING_INVALID_ARGUMENT;
    *out_dma_address = ring->dma_base +
        (uint64_t)ring->consumer_index * DAK_XHCI_TRB_BYTES;
    return DAK_XHCI_RING_OK;
}

const char *dak_xhci_ring_status_name(dak_xhci_ring_status status) {
    switch (status) {
        case DAK_XHCI_RING_OK: return "ok";
        case DAK_XHCI_RING_EMPTY: return "empty";
        case DAK_XHCI_RING_FULL: return "full";
        case DAK_XHCI_RING_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_XHCI_RING_NOT_INITIALIZED: return "not-initialized";
    }
    return "unknown";
}
