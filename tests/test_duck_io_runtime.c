#include "duck_nvme.h"
#include "duck_xhci.h"

#include <stdint.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

static int test_xhci(void)
{
    _Alignas(16) duck_xhci_trb transfer_entries[4];
    _Alignas(16) duck_xhci_trb event_entries[4];
    duck_xhci_ring transfer, events;
    duck_xhci_trb event;
    CHECK(duck_xhci_ring_init(&transfer, transfer_entries, 4u, 0x100000u, 0) == DUCK_XHCI_OK);
    CHECK(duck_xhci_ring_push(&transfer, 0x200000u, 8u, UINT32_C(1) << 10u) == DUCK_XHCI_OK);
    CHECK(duck_xhci_ring_push(&transfer, 0x201000u, 16u, UINT32_C(1) << 10u) == DUCK_XHCI_OK);
    CHECK(duck_xhci_ring_push(&transfer, 0x202000u, 8u, UINT32_C(1) << 10u) == DUCK_XHCI_OK);
    CHECK(transfer.enqueue_index == 0u && transfer.producer_cycle == 0u);
    CHECK(duck_xhci_ring_push(&transfer, 0x203000u, 8u, UINT32_C(1) << 10u) == DUCK_XHCI_FULL);
    CHECK(duck_xhci_ring_invariants_valid(&transfer));
    CHECK((transfer_entries[3].control & UINT32_C(0x00000003)) == UINT32_C(0x00000003));

    CHECK(duck_xhci_ring_init(&events, event_entries, 4u, 0x300000u, 1) == DUCK_XHCI_OK);
    event_entries[0].parameter = 0xabcdu;
    event_entries[0].control = 1u;
    CHECK(duck_xhci_event_pop(&events, &event) == DUCK_XHCI_OK);
    CHECK(event.parameter == 0xabcdu);
    CHECK(duck_xhci_event_pop(&events, &event) == DUCK_XHCI_EMPTY);
    return 1;
}

static int test_nvme(void)
{
    _Alignas(64) duck_nvme_command submission[4];
    _Alignas(16) duck_nvme_completion completion[4];
    duck_nvme_queue queue;
    duck_nvme_command command = {{0u}};
    duck_nvme_completion received;
    duck_nvme_prp prp;
    uint16_t cid = 0u;
    uint64_t pages[3] = {0x201000u, 0x202000u, 0x203000u};
    uint64_t list[4] = {0u};

    CHECK(duck_nvme_queue_init(&queue, submission, completion, 4u) == DUCK_NVME_OK);
    command.cdw[0] = 0x81u;
    CHECK(duck_nvme_submit(&queue, &command, &cid) == DUCK_NVME_OK);
    CHECK(cid == 1u);
    CHECK((submission[0].cdw[0] & UINT32_C(0xffff)) == 0x81u);
    CHECK((submission[0].cdw[0] >> 16u) == cid);
    completion[0].result = 0x55u;
    completion[0].command_id = cid;
    completion[0].submission_head = 1u;
    completion[0].status = 1u;
    CHECK(duck_nvme_poll_completion(&queue, &received) == DUCK_NVME_OK);
    CHECK(received.result == 0x55u && received.command_id == cid);
    CHECK(duck_nvme_poll_completion(&queue, &received) == DUCK_NVME_COMPLETION_EMPTY);

    CHECK(duck_nvme_build_prp(0x200100u, 100u, NULL, 0u, NULL, 0u, 0u, &prp) == DUCK_NVME_OK);
    CHECK(prp.prp1 == 0x200100u && prp.prp2 == 0u);
    CHECK(duck_nvme_build_prp(0x200100u, 5000u, pages, 1u, NULL, 0u, 0u, &prp) == DUCK_NVME_OK);
    CHECK(prp.prp2 == pages[0]);
    CHECK(duck_nvme_build_prp(0x200100u, 9000u, pages, 2u, list, 4u, 0x300000u, &prp) == DUCK_NVME_OK);
    CHECK(prp.prp2 == 0x300000u && prp.list_entries == 2u);
    CHECK(list[0] == pages[0] && list[1] == pages[1]);
    CHECK(duck_nvme_build_prp(0x200100u, 9000u, pages, 1u, NULL, 0u, 0u, &prp) == DUCK_NVME_PRP_INVALID);
    return 1;
}

int main(void)
{
    if (!test_xhci() || !test_nvme()) return 1;
    puts("Duck I/O runtime tests: ok");
    return 0;
}
