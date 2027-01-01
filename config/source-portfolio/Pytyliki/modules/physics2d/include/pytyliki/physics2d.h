#ifndef PYTYLIKI_PHYSICS2D_H
#define PYTYLIKI_PHYSICS2D_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_PHYSICS2D_ABI_VERSION 1u
#define PL_PHYSICS2D_MAX_BODIES 256u
#define PL_PHYSICS2D_BODY_ACTIVE (1u << 0)

typedef enum {
    PL_PHYSICS2D_OK = 0,
    PL_PHYSICS2D_INVALID_ARGUMENT = 1,
    PL_PHYSICS2D_OUT_OF_RANGE = 2,
    PL_PHYSICS2D_BUFFER_TOO_SMALL = 3
} pl_physics2d_status_t;

typedef struct {
    uint64_t entity_id;
    uint32_t generation;
    uint32_t flags;
    int32_t min_x_q16;
    int32_t min_y_q16;
    int32_t max_x_q16;
    int32_t max_y_q16;
    uint32_t collision_layer;
    uint32_t collision_mask;
} pl_physics2d_body_t;

typedef struct {
    uint64_t entity_id;
    uint32_t generation;
} pl_physics2d_handle_t;

typedef struct {
    pl_physics2d_handle_t first;
    pl_physics2d_handle_t second;
} pl_physics2d_pair_t;

/*
 * Deterministic AABB broad phase.
 *
 * Input bodies must be sorted by strictly increasing entity_id. IDs and
 * generations are nonzero. Active bodies must have positive-width/height
 * bounds. Bounds are half-open Q16.16 rectangles; merely touching edges do
 * not collide. Collision layers/masks are symmetric filters.
 *
 * The function performs no allocation and writes no pair until the complete
 * input has been validated and output capacity is known to be sufficient.
 * Pass pairs=NULL and pair_capacity=0 to query the required pair count.
 */
pl_physics2d_status_t pl_physics2d_broadphase_aabb(
    const pl_physics2d_body_t *bodies,
    size_t body_count,
    pl_physics2d_pair_t *pairs,
    size_t pair_capacity,
    size_t *pair_count_out
);

const char *pl_physics2d_status_string(pl_physics2d_status_t status);

#ifdef __cplusplus
}
#endif

#endif
