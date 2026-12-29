#include "workframe.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_catalog_and_lookup(void) {
    size_t count = 0u;
    const pl_workframe_kind *catalog = pl_workframe_catalog(&count);
    assert(catalog != NULL);
    assert(count == PL_WORKFRAME_KIND_COUNT);
    assert(strcmp(catalog[0].label, u8"\u0444\u0440\u0435\u0439\u043c") == 0);
    assert(pl_workframe_find("workframe.frame.v1") == &catalog[0]);
    assert(pl_workframe_find(u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c-\u0441\u0435\u0442\u043a\u0430") != NULL);
    assert(pl_workframe_find("not-a-workframe") == NULL);
    assert(pl_workframe_find(NULL) == NULL);
}

static void test_autocreate_builds_bounded_minimum_graph(void) {
    const pl_workframe_spec specs[] = {
        {"cpu.workers", u8"\u0432\u043e\u0440\u043a", 2u, 8u, 2u, 7000u},
        {"mesh.workers", "workframe.workframe-mesh.v1", 1u, 4u, 1u, 6500u}
    };
    pl_workframe_instance storage[16];
    pl_workframe_plan plan = {storage, 0u, 16u};
    pl_workframe_error error;

    assert(pl_workframe_autocreate(specs, 2u, 10u, &plan, &error));
    assert(plan.length == 3u);
    assert(strcmp(plan.items[0].template_id, "cpu.workers") == 0);
    assert(strcmp(plan.items[0].kind_id, "workframe.work.v1") == 0);
    assert(plan.items[0].replica_index == 0u);
    assert(plan.items[1].replica_index == 1u);
    assert(strcmp(plan.items[2].template_id, "mesh.workers") == 0);
    assert(plan.items[2].replica_index == 0u);
}

static void test_autocreate_rejects_bad_specs_without_partial_output(void) {
    const pl_workframe_spec unknown[] = {
        {"bad.kind", "unknown-kind", 1u, 2u, 1u, 7000u}
    };
    const pl_workframe_spec duplicate[] = {
        {"same.id", u8"\u0432\u043e\u0440\u043a", 1u, 2u, 1u, 7000u},
        {"same.id", u8"\u0444\u0440\u0435\u0439\u043c", 1u, 2u, 1u, 7000u}
    };
    const pl_workframe_spec too_many[] = {
        {"first", u8"\u0432\u043e\u0440\u043a", 2u, 4u, 2u, 7000u},
        {"second", u8"\u0444\u0440\u0435\u0439\u043c", 2u, 4u, 2u, 7000u}
    };
    pl_workframe_instance storage[8];
    pl_workframe_plan plan = {storage, 0u, 8u};
    pl_workframe_error error;

    assert(!pl_workframe_autocreate(unknown, 1u, 8u, &plan, &error));
    assert(plan.length == 0u && error.message[0] != '\0');
    assert(!pl_workframe_autocreate(duplicate, 2u, 8u, &plan, &error));
    assert(plan.length == 0u);
    assert(!pl_workframe_autocreate(too_many, 2u, 3u, &plan, &error));
    assert(plan.length == 0u);
}

static void test_scale_hysteresis_and_bounds(void) {
    size_t desired = 0u;
    pl_workframe_error error;

    assert(pl_workframe_next_instances(2u, 9000u, 7000u, 1u, 5u, 1u,
                                       &desired, &error));
    assert(desired == 3u);
    assert(pl_workframe_next_instances(4u, 3000u, 7000u, 1u, 5u, 1u,
                                       &desired, &error));
    assert(desired == 3u);
    assert(pl_workframe_next_instances(2u, 7000u, 7000u, 1u, 5u, 1u,
                                       &desired, &error));
    assert(desired == 2u);
    assert(pl_workframe_next_instances(4u, 10000u, 7000u, 1u, 5u, 8u,
                                       &desired, &error));
    assert(desired == 5u);
    assert(pl_workframe_next_instances(2u, 0u, 7000u, 1u, 5u, 8u,
                                       &desired, &error));
    assert(desired == 1u);
}

static void test_autoscale_reconciles_graph_atomically(void) {
    const pl_workframe_spec specs[] = {
        {"cpu.workers", u8"\u0432\u043e\u0440\u043a", 1u, 5u, 2u, 7000u},
        {"mesh.workers", u8"\u0432\u043e\u0440\u043a\u0444\u0440\u0435\u0439\u043c-\u0441\u0435\u0442\u043a\u0430", 1u, 5u, 4u, 7000u}
    };
    const unsigned loads[] = {9000u, 3000u};
    pl_workframe_instance storage[16];
    pl_workframe_plan plan = {storage, 0u, 16u};
    pl_workframe_error error;

    assert(pl_workframe_autoscale(specs, loads, 2u, 8u, 1u, &plan, &error));
    assert(plan.length == 6u);
    assert(strcmp(plan.items[2].template_id, "cpu.workers") == 0);
    assert(plan.items[2].replica_index == 2u);
    assert(strcmp(plan.items[5].template_id, "mesh.workers") == 0);
    assert(plan.items[5].replica_index == 2u);

    assert(!pl_workframe_autoscale(specs, loads, 2u, 5u, 1u, &plan, &error));
    assert(plan.length == 0u);
    assert(strstr(error.message, "budget") != NULL);
}

static void test_autoscale_rejects_invalid_observations(void) {
    const pl_workframe_spec specs[] = {
        {"cpu.workers", u8"\u0432\u043e\u0440\u043a", 1u, 5u, 2u, 7000u}
    };
    const unsigned bad_loads[] = {10001u};
    pl_workframe_instance storage[8];
    pl_workframe_plan plan = {storage, 0u, 8u};
    pl_workframe_error error;

    assert(!pl_workframe_autoscale(specs, bad_loads, 1u, 8u, 1u, &plan, &error));
    assert(plan.length == 0u);
}

int main(void) {
    test_catalog_and_lookup();
    test_autocreate_builds_bounded_minimum_graph();
    test_autocreate_rejects_bad_specs_without_partial_output();
    test_scale_hysteresis_and_bounds();
    test_autoscale_reconciles_graph_atomically();
    test_autoscale_rejects_invalid_observations();
    puts("Pytyliki workframe autoscaling tests passed");
    return 0;
}
