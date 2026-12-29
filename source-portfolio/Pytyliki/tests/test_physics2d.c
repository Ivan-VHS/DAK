#include <pytyliki/physics2d.h>

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <string.h>

static pl_physics2d_body_t body(uint64_t id, int32_t min_x, int32_t min_y,
                                int32_t max_x, int32_t max_y,
                                uint32_t layer, uint32_t mask) {
    pl_physics2d_body_t value;
    memset(&value, 0, sizeof(value));
    value.entity_id = id;
    value.generation = 1u;
    value.flags = PL_PHYSICS2D_BODY_ACTIVE;
    value.min_x_q16 = min_x;
    value.min_y_q16 = min_y;
    value.max_x_q16 = max_x;
    value.max_y_q16 = max_y;
    value.collision_layer = layer;
    value.collision_mask = mask;
    return value;
}

static void test_stable_pairs_and_symmetric_filters(void) {
    pl_physics2d_body_t bodies[5] = {
        body(10u, 0, 0, 2, 2, 1u, 2u),
        body(20u, 1, 1, 3, 3, 2u, 1u),
        body(30u, 2, 1, 4, 3, 1u, 2u),
        body(40u, 8, 8, 9, 9, 1u, 2u),
        body(50u, 0, 0, 2, 2, 1u, 2u)
    };
    pl_physics2d_pair_t pairs[4];
    size_t required = 0u;

    bodies[4].flags = 0u;
    assert(pl_physics2d_broadphase_aabb(bodies, 5u, NULL, 0u, &required) ==
           PL_PHYSICS2D_BUFFER_TOO_SMALL);
    assert(required == 2u);

    assert(pl_physics2d_broadphase_aabb(bodies, 5u, pairs, 4u, &required) ==
           PL_PHYSICS2D_OK);
    assert(required == 2u);
    assert(pairs[0].first.entity_id == 10u);
    assert(pairs[0].second.entity_id == 20u);
    assert(pairs[1].first.entity_id == 20u);
    assert(pairs[1].second.entity_id == 30u);
    assert(pairs[0].first.generation == 1u &&
           pairs[0].second.generation == 1u);
}

static void test_capacity_failure_does_not_write_partial_pairs(void) {
    pl_physics2d_body_t bodies[2] = {
        body(1u, 0, 0, 10, 10, 1u, 1u),
        body(2u, 1, 1, 11, 11, 1u, 1u)
    };
    pl_physics2d_pair_t output;
    size_t required = 0u;

    memset(&output, 0xA5, sizeof(output));
    assert(pl_physics2d_broadphase_aabb(bodies, 2u, &output, 0u, &required) ==
           PL_PHYSICS2D_BUFFER_TOO_SMALL);
    assert(required == 1u);
    assert(((const unsigned char *)&output)[0] == 0xA5u);

    assert(pl_physics2d_broadphase_aabb(bodies, 2u, &output, 1u, &required) ==
           PL_PHYSICS2D_OK);
    assert(output.first.entity_id == 1u && output.second.entity_id == 2u);
}

static void test_invalid_inputs_fail_closed(void) {
    pl_physics2d_body_t bodies[2] = {
        body(2u, 0, 0, 10, 10, 1u, 1u),
        body(1u, 1, 1, 11, 11, 1u, 1u)
    };
    pl_physics2d_pair_t output;
    size_t required = 99u;

    memset(&output, 0x5A, sizeof(output));
    assert(pl_physics2d_broadphase_aabb(bodies, 2u, &output, 1u, &required) ==
           PL_PHYSICS2D_INVALID_ARGUMENT);
    assert(required == 0u);
    assert(((const unsigned char *)&output)[0] == 0x5Au);

    bodies[0].entity_id = 1u;
    bodies[1].entity_id = 2u;
    bodies[0].min_x_q16 = bodies[0].max_x_q16;
    assert(pl_physics2d_broadphase_aabb(bodies, 2u, &output, 1u, &required) ==
           PL_PHYSICS2D_INVALID_ARGUMENT);

    assert(pl_physics2d_broadphase_aabb(NULL, 1u, &output, 1u, &required) ==
           PL_PHYSICS2D_INVALID_ARGUMENT);
    assert(pl_physics2d_broadphase_aabb(bodies, PL_PHYSICS2D_MAX_BODIES + 1u,
                                        &output, 1u, &required) ==
           PL_PHYSICS2D_OUT_OF_RANGE);
}

int main(void) {
    test_stable_pairs_and_symmetric_filters();
    test_capacity_failure_does_not_write_partial_pairs();
    test_invalid_inputs_fail_closed();
    assert(strcmp(pl_physics2d_status_string(PL_PHYSICS2D_OK), "success") == 0);
    return 0;
}
