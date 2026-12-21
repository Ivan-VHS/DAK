#ifndef DAK_GAME_HOPE_YOU_RISE_BRIDGE_H
#define DAK_GAME_HOPE_YOU_RISE_BRIDGE_H

#include "dak/game/engine.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_HYR_BRIDGE_ABI_MAJOR 1U
#define DAK_GAME_HYR_BRIDGE_ABI_MINOR 0U
#define DAK_GAME_HYR_MAX_RENDER_ENTITIES DAK_GAME_ENGINE_MAX_ENTITIES
#define DAK_GAME_HYR_DEFAULT_MATERIAL_ID UINT64_C(0)

typedef enum DakGameHyrVisualKind {
    DAK_GAME_HYR_VISUAL_SPRITE = 1U
} DakGameHyrVisualKind;

/*
 * Generation-qualified identity in the render projection.
 * World generation is carried once by the snapshot; slot generation prevents
 * a recycled simulation slot from being mistaken for an earlier entity.
 */
typedef struct DakGameHyrEntity {
    uint32_t slot_index;
    uint32_t slot_generation;
} DakGameHyrEntity;

/*
 * Render-facing structure-of-arrays projection. DAK remains the sole
 * simulation ECS owner. Transforms retain DAK's authoritative Q16.16 layout.
 * Resource IDs are opaque host-issued identities, not pointers or permissions.
 * Material ID zero means that a renderer-selected default material is used.
 *
 * All output arrays are caller-owned, pairwise disjoint and sized for
 * capacity elements. The bridge never allocates, retains pointers or mutates
 * the source world. It currently exports entities with Transform + Sprite.
 */
typedef struct DakGameHyrSnapshot {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint64_t source_world_generation;
    size_t count;
    size_t capacity;
    DakGameHyrEntity *entities;
    DakGameTransform *transforms;
    uint64_t *resource_ids;
    uint64_t *material_ids;
    uint32_t *visual_kinds;
    uint32_t *tints_argb;
    int32_t *render_layers;
} DakGameHyrSnapshot;

/*
 * Produce a deterministic render projection ordered by simulation slot index.
 * On DAK_GAME_BUFFER_TOO_SMALL, count is set to the required record count and
 * no output array is partially modified. Empty snapshots need no arrays.
 */
DakGameStatus dak_game_world_build_hyr_snapshot(
    const DakGameWorld *world,
    DakGameHyrSnapshot *snapshot
);

#ifdef __cplusplus
}
#endif

#endif
