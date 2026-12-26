#include "xhci_ring.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define TRB_TYPE(value) ((uint32_t)(value) << DAK_XHCI_TRB_TYPE_SHIFT)

static void test_trb_layout_and_invalid_initialization(void) {
    dak_xhci_producer_ring ring;
    _Alignas(16) dak_xhci_trb storage[8];
    assert(sizeof(dak_xhci_trb) == 16u);
    assert(dak_xhci_producer_ring_init(NULL, storage, 8u, 0x1000u) ==
           DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_producer_ring_init(&ring, NULL, 8u, 0x1000u) ==
           DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_producer_ring_init(&ring, storage, 3u, 0x1000u) ==
           DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_producer_ring_init(&ring, storage, 6u, 0x1000u) ==
           DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_producer_ring_init(&ring, storage, 8u, 0x1008u) ==
           DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_producer_ring_init(&ring, storage, 8u, 0u) ==
           DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_producer_ring_init(&ring, storage, 8u, UINT64_MAX - 32u) ==
           DAK_XHCI_RING_INVALID_ARGUMENT);
}

static void test_producer_ring_capacity_link_and_cycle_toggle(void) {
    dak_xhci_producer_ring ring;
    _Alignas(16) dak_xhci_trb storage[4];
    uint64_t address = 0u;

    assert(dak_xhci_producer_ring_init(&ring, storage, 4u, 0x4000u) ==
           DAK_XHCI_RING_OK);
    assert(storage[3].parameter == 0x4000u);
    assert(((storage[3].control & DAK_XHCI_TRB_TYPE_MASK) >>
            DAK_XHCI_TRB_TYPE_SHIFT) == DAK_XHCI_LINK_TRB_TYPE);
    assert((storage[3].control & DAK_XHCI_LINK_TOGGLE_CYCLE) != 0u);
    assert((storage[3].control & DAK_XHCI_TRB_CYCLE) != 0u);

    assert(dak_xhci_producer_ring_submit(
        &ring, 0x1111u, 7u, TRB_TYPE(1u), &address
    ) == DAK_XHCI_RING_OK);
    assert(address == 0x4000u && (storage[0].control & 1u) == 1u);
    assert(dak_xhci_producer_ring_submit(
        &ring, 0x2222u, 8u, TRB_TYPE(2u), &address
    ) == DAK_XHCI_RING_OK);
    assert(address == 0x4010u);
    assert(dak_xhci_producer_ring_submit(
        &ring, 0x3333u, 9u, TRB_TYPE(3u), &address
    ) == DAK_XHCI_RING_OK);
    assert(address == 0x4020u);
    assert(ring.outstanding_trbs == 3u);
    assert(dak_xhci_producer_ring_submit(
        &ring, 0x4444u, 10u, TRB_TYPE(1u), &address
    ) == DAK_XHCI_RING_FULL);

    assert(dak_xhci_producer_ring_reclaim(&ring, 1u) == DAK_XHCI_RING_OK);
    assert(dak_xhci_producer_ring_submit(
        &ring, 0x4444u, 10u, TRB_TYPE(1u), &address
    ) == DAK_XHCI_RING_OK);
    assert(address == 0x4000u);
    assert((storage[0].control & DAK_XHCI_TRB_CYCLE) == 0u);
    assert((storage[3].control & DAK_XHCI_TRB_CYCLE) != 0u);
    assert((storage[3].control & DAK_XHCI_LINK_TOGGLE_CYCLE) != 0u);
    assert(dak_xhci_producer_ring_reclaim(&ring, 4u) ==
           DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_producer_ring_reclaim(&ring, 3u) == DAK_XHCI_RING_OK);
    assert(ring.outstanding_trbs == 0u);
}

static void test_producer_rejects_software_owned_cycle_and_link_trbs(void) {
    dak_xhci_producer_ring ring;
    _Alignas(16) dak_xhci_trb storage[4];
    uint64_t address = 0u;

    assert(dak_xhci_producer_ring_init(&ring, storage, 4u, 0x8000u) ==
           DAK_XHCI_RING_OK);
    assert(dak_xhci_producer_ring_submit(
        &ring, 0u, 0u, 0u, &address
    ) == DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_producer_ring_submit(
        &ring, 0u, 0u, TRB_TYPE(DAK_XHCI_LINK_TRB_TYPE), &address
    ) == DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_producer_ring_submit(
        &ring, 0u, 0u, TRB_TYPE(1u) | DAK_XHCI_TRB_CYCLE, &address
    ) == DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_producer_ring_submit(
        &ring, 0x1234u, 0x55u, TRB_TYPE(1u), NULL
    ) == DAK_XHCI_RING_INVALID_ARGUMENT);
}

static void test_event_ring_phase_and_dequeue_address(void) {
    dak_xhci_event_ring ring;
    _Alignas(16) dak_xhci_trb storage[4];
    dak_xhci_trb event;
    uint64_t dequeue = 0u;

    assert(dak_xhci_event_ring_init(&ring, storage, 4u, 0x9000u) ==
           DAK_XHCI_RING_OK);
    assert(dak_xhci_event_ring_dequeue_address(&ring, &dequeue) ==
           DAK_XHCI_RING_OK);
    assert(dequeue == 0x9000u);
    assert(dak_xhci_event_ring_pop(&ring, &event) == DAK_XHCI_RING_EMPTY);

    storage[0].parameter = 0xabcdu;
    storage[0].status = 0x1234u;
    storage[0].control = TRB_TYPE(32u) | DAK_XHCI_TRB_CYCLE;
    assert(dak_xhci_event_ring_pop(&ring, &event) == DAK_XHCI_RING_OK);
    assert(event.parameter == 0xabcdu && event.status == 0x1234u);
    assert((event.control & DAK_XHCI_TRB_CYCLE) != 0u);

    for (uint16_t index = 1u; index < 4u; ++index) {
        storage[index].parameter = (uint64_t)index;
        storage[index].status = index;
        storage[index].control = TRB_TYPE(32u) | DAK_XHCI_TRB_CYCLE;
        assert(dak_xhci_event_ring_pop(&ring, &event) == DAK_XHCI_RING_OK);
    }
    assert(ring.consumer_index == 0u && ring.cycle_state == 0u);
    assert(dak_xhci_event_ring_dequeue_address(&ring, &dequeue) ==
           DAK_XHCI_RING_OK);
    assert(dequeue == 0x9000u);
    assert(dak_xhci_event_ring_pop(&ring, &event) == DAK_XHCI_RING_EMPTY);

    storage[0].parameter = 0xfeedu;
    storage[0].status = 0x77u;
    storage[0].control = TRB_TYPE(32u);
    assert(dak_xhci_event_ring_pop(&ring, &event) == DAK_XHCI_RING_OK);
    assert(event.parameter == 0xfeedu && event.status == 0x77u);
    assert((event.control & DAK_XHCI_TRB_CYCLE) == 0u);
}

static void test_event_ring_rejects_aliasing_output(void) {
    dak_xhci_event_ring ring;
    _Alignas(16) dak_xhci_trb storage[4];
    assert(dak_xhci_event_ring_init(&ring, storage, 4u, 0xa000u) ==
           DAK_XHCI_RING_OK);
    assert(dak_xhci_event_ring_pop(&ring, &storage[1]) ==
           DAK_XHCI_RING_INVALID_ARGUMENT);
    assert(dak_xhci_event_ring_pop(&ring, NULL) ==
           DAK_XHCI_RING_INVALID_ARGUMENT);
}

int main(void) {
    test_trb_layout_and_invalid_initialization();
    test_producer_ring_capacity_link_and_cycle_toggle();
    test_producer_rejects_software_owned_cycle_and_link_trbs();
    test_event_ring_phase_and_dequeue_address();
    test_event_ring_rejects_aliasing_output();
    puts("Duck xHCI ring tests passed");
    return 0;
}
