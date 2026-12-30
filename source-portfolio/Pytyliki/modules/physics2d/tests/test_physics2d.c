#include <pytyliki/physics2d.h>

#include <assert.h>
#include <stddef.h>

static pl_physics2d_body_t body(uint64_t id, int32_t min_x, int32_t max_x) {
    pl_physics2d_body_t value = {
        id, 1u, PL_PHYSICS2D_BODY_ACTIVE,
        min_x, 0, max_x, 100,
        1u, 1u
    };
    return value;
}

int main(void) {
    pl_physics2d_body_t bodies[2] = {
        body(1u, 0, 100),
        body(2u, 50, 150)
    };
    pl_physics2d_pair_t pairs[1];
    size_t pair_count = 0u;

    assert(pl_physics2d_broadphase_aabb(
        bodies, 2u, pairs, 1u, &pair_count) == PL_PHYSICS2D_OK);
    assert(pair_count == 1u);
    assert(pairs[0].first.entity_id == 1u);
    assert(pairs[0].second.entity_id == 2u);

    bodies[1] = body(2u, 100, 150);
    assert(pl_physics2d_broadphase_aabb(
        bodies, 2u, pairs, 1u, &pair_count) == PL_PHYSICS2D_OK);
    assert(pair_count == 0u); /* touching half-open edges do not collide */

    bodies[1] = body(2u, 50, 150);
    assert(pl_physics2d_broadphase_aabb(
        bodies, 2u, pairs, 0u, &pair_count) == PL_PHYSICS2D_BUFFER_TOO_SMALL);
    assert(pair_count == 1u);

    /* Union-backed buffers deliberately alias at the same address. */
    union {
        pl_physics2d_body_t input[2];
        pl_physics2d_pair_t output[2];
    } shared;
    shared.input[0] = body(1u, 0, 100);
    shared.input[1] = body(2u, 50, 150);
    assert(pl_physics2d_broadphase_aabb(
        shared.input, 2u, shared.output, 2u, &pair_count)
        == PL_PHYSICS2D_INVALID_ARGUMENT);
    assert(pair_count == 1u);

    return 0;
}
