#include "duck_xhci.h"

#include <stddef.h>

_Static_assert(sizeof(duck_xhci_trb) == DUCK_XHCI_TRB_BYTES, "xHCI TRB must be 16 bytes");

static void clear_bytes(void *pointer, size_t length)
{
    uint8_t *bytes = (uint8_t *)pointer;
    size_t index;
    for (index = 0u; index < length; ++index) bytes[index] = 0u;
}

duck_xhci_status duck_xhci_ring_init(
    duck_xhci_ring *ring, duck_xhci_trb *entries,
    uint32_t entry_count, uint64_t dma_address, int event_ring
)
{
    uint32_t index;
    if (ring == NULL || entries == NULL || entry_count < 4u ||
        entry_count > DUCK_XHCI_MAX_RING_ENTRIES ||
        ((uintptr_t)entries & (uintptr_t)15u) != 0u ||
        (dma_address & UINT64_C(15)) != 0u ||
        (event_ring != 0 && event_ring != 1)) return DUCK_XHCI_INVALID_ARGUMENT;
    clear_bytes(ring, sizeof(*ring));
    clear_bytes(entries, (size_t)entry_count * sizeof(*entries));
    ring->entries = entries;
    ring->dma_address = dma_address;
    ring->entry_count = entry_count;
    ring->producer_cycle = 1u;
    ring->consumer_cycle = 1u;
    ring->event_ring = (uint8_t)event_ring;
    ring->initialized = 1u;
    if (event_ring == 0) {
        const uint32_t link = entry_count - 1u;
        entries[link].parameter = dma_address;
        entries[link].status = 0u;
        entries[link].control = (DUCK_XHCI_TRB_TYPE_LINK << DUCK_XHCI_TRB_TYPE_SHIFT) |
            DUCK_XHCI_TRB_TOGGLE_CYCLE | DUCK_XHCI_TRB_CYCLE;
    }
    for (index = 0u; index < entry_count; ++index) {
        if (event_ring == 0 && index == entry_count - 1u) continue;
        entries[index].control = 0u;
    }
    return DUCK_XHCI_OK;
}

duck_xhci_status duck_xhci_ring_push(
    duck_xhci_ring *ring, uint64_t parameter,
    uint32_t status, uint32_t control
)
{
    duck_xhci_trb *trb;
    uint32_t link_index;
    if (ring == NULL || ring->initialized == 0u || ring->event_ring != 0u)
        return DUCK_XHCI_INVALID_RING;
    if (ring->used >= ring->entry_count - 2u) return DUCK_XHCI_FULL;
    trb = &ring->entries[ring->enqueue_index];
    trb->parameter = parameter;
    trb->status = status;
    trb->control = (control & ~DUCK_XHCI_TRB_CYCLE) | ring->producer_cycle;
    ++ring->used;
    ++ring->enqueue_index;
    link_index = ring->entry_count - 1u;
    if (ring->enqueue_index == link_index) {
        ring->entries[link_index].parameter = ring->dma_address;
        ring->entries[link_index].status = 0u;
        ring->entries[link_index].control =
            (DUCK_XHCI_TRB_TYPE_LINK << DUCK_XHCI_TRB_TYPE_SHIFT) |
            DUCK_XHCI_TRB_TOGGLE_CYCLE |
            (ring->producer_cycle != 0u ? DUCK_XHCI_TRB_CYCLE : 0u);
        ring->enqueue_index = 0u;
        ring->producer_cycle ^= 1u;
    }
    return DUCK_XHCI_OK;
}

duck_xhci_status duck_xhci_event_pop(duck_xhci_ring *ring, duck_xhci_trb *event)
{
    duck_xhci_trb *source;
    if (ring == NULL || event == NULL || ring->initialized == 0u || ring->event_ring == 0u)
        return DUCK_XHCI_INVALID_RING;
    source = &ring->entries[ring->dequeue_index];
    if ((source->control & DUCK_XHCI_TRB_CYCLE) != ring->consumer_cycle)
        return DUCK_XHCI_EMPTY;
    *event = *source;
    ++ring->dequeue_index;
    if (ring->dequeue_index == ring->entry_count) {
        ring->dequeue_index = 0u;
        ring->consumer_cycle ^= 1u;
    }
    return DUCK_XHCI_OK;
}

int duck_xhci_ring_invariants_valid(const duck_xhci_ring *ring)
{
    if (ring == NULL || ring->initialized == 0u || ring->entries == NULL ||
        ring->entry_count < 4u || ring->entry_count > DUCK_XHCI_MAX_RING_ENTRIES ||
        ring->producer_cycle > 1u || ring->consumer_cycle > 1u ||
        ring->enqueue_index >= ring->entry_count ||
        ring->dequeue_index >= ring->entry_count) return 0;
    if (ring->event_ring != 0u) {
        if (ring->used != 0u) return 0;
    } else if (ring->used > ring->entry_count - 2u ||
        ring->enqueue_index == ring->entry_count - 1u) return 0;
    return 1;
}
