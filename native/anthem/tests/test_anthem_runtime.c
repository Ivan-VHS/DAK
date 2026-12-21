#include "dak/anthem_runtime.h"

#include <assert.h>
#include <stdint.h>

static void test_pmm_invariant(void) {
    dak_anthem_pmm p;
    assert(dak_anthem_pmm_init(&p, 100u) == DAK_ANTHEM_OK);
    assert(dak_anthem_pmm_reserve(&p, 70u) == DAK_ANTHEM_OK);
    assert(p.total_pages == p.used_pages + p.free_pages);
    assert(dak_anthem_pmm_reserve(&p, 31u) == DAK_ANTHEM_ENOMEM);
    assert(p.used_pages == 70u && p.free_pages == 30u);
    assert(dak_anthem_pmm_release(&p, 70u) == DAK_ANTHEM_OK);
    assert(p.free_pages == 100u);
}

static void test_arena_failure_is_atomic(void) {
    dak_anthem_arena a;
    uintptr_t ptr = 123u;
    assert(dak_anthem_arena_init(&a, (uintptr_t)0x1000u, 64u) == DAK_ANTHEM_OK);
    assert(dak_anthem_arena_alloc(&a, 8u, 16u, &ptr) == DAK_ANTHEM_OK);
    size_t before = a.offset;
    assert(dak_anthem_arena_alloc(&a, 100u, 8u, &ptr) == DAK_ANTHEM_ENOMEM);
    assert(a.offset == before && ptr == 0u);
    dak_anthem_arena_reset(&a);
    assert(a.offset == 0u && a.allocations == 0u);
}

static void test_bounded_queue(void) {
    dak_anthem_event_queue q = {0};
    dak_anthem_event e = {1u, 2u, 3u, 4u}, out;
    for (size_t i = 0; i < DAK_ANTHEM_MAX_QUEUE; ++i)
        assert(dak_anthem_queue_push(&q, &e) == DAK_ANTHEM_OK);
    assert(dak_anthem_queue_push(&q, &e) == DAK_ANTHEM_ELIMIT);
    assert(dak_anthem_queue_pop(&q, &out) == DAK_ANTHEM_OK);
    assert(out.sequence == e.sequence);
    assert(dak_anthem_queue_pop(&q, &out) == DAK_ANTHEM_OK);
}

static void test_capability_and_frame_fail_closed(void) {
    assert(dak_anthem_cap_has(12u, 4u));
    assert(!dak_anthem_cap_has(12u, 3u));
    assert(!dak_anthem_cap_has(12u, 0u));
    assert(dak_anthem_frame_budget(120u) == 8333u);
    assert(dak_anthem_frame_budget(75u) == 0u);
}

int main(void) {
    test_pmm_invariant();
    test_arena_failure_is_atomic();
    test_bounded_queue();
    test_capability_and_frame_fail_closed();
    return 0;
}
