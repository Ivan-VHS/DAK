#include "processor_affinity.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>

static int same_processors(const pl_tr_affinity_info *left,
                           const pl_tr_affinity_info *right) {
    if (left->processor_group_count != right->processor_group_count ||
        left->current_group != right->current_group ||
        left->processor_count != right->processor_count) return 0;
    for (uint32_t i = 0u; i < left->processor_count; ++i) {
        if (left->logical_processors[i] != right->logical_processors[i]) return 0;
    }
    return 1;
}

int main(void) {
    pl_tr_affinity_info before;
    pl_tr_affinity_info pinned;
    pl_tr_affinity_info restored;
    pl_tr_affinity_lease lease;
    uint32_t target;

    assert(pl_tr_affinity_query_current(NULL) != 0);
    if (pl_tr_affinity_query_current(&before) != 0 ||
        before.processor_count == 0u ||
        before.processor_count > PL_TR_AFFINITY_MAX_PROCESSORS) {
        puts("processor affinity round-trip skipped: platform query unavailable");
        return 0;
    }

    target = before.logical_processors[0];
    assert(pl_tr_affinity_preview(before.current_group, target) == 0);
    pl_tr_affinity_lease_init(&lease);
    assert(pl_tr_affinity_apply_current(before.current_group, target, &lease) == 0);
    assert(lease.active == 1u);
    assert(pl_tr_affinity_apply_current(before.current_group, target, &lease) != 0);

    assert(pl_tr_affinity_query_current(&pinned) == 0);
    assert(pinned.current_group == before.current_group);
    assert(pinned.processor_count == 1u);
    assert(pinned.logical_processors[0] == target);

    assert(pl_tr_affinity_restore_current(&lease) == 0);
    assert(lease.active == 0u);
    assert(pl_tr_affinity_restore_current(&lease) != 0);
    assert(pl_tr_affinity_query_current(&restored) == 0);
    assert(same_processors(&before, &restored));

    puts("Pytyliki scoped processor-affinity round-trip passed");
    return 0;
}
