#ifndef POTREBY_HYR_ENGINE_H
#define POTREBY_HYR_ENGINE_H

#include <stddef.h>
#include <stdint.h>

#include "hyr/hyr.h"
#include "potreby/combat.h"
#include "reaper/hope_you_rise_presentation.h"

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_HYR_ENGINE_ABI_VERSION 1U
#define POTREBY_HYR_ENGINE_TICK_HZ POTREBY_FRAME_RATE_HZ
#define POTREBY_HYR_ENGINE_Q16_PER_PIXEL HYR_Q16_ONE
#define POTREBY_HYR_ENGINE_FIGHTERS POTREBY_FIGHTER_COUNT

typedef enum PotrebyHyrEngineStatus {
    POTREBY_HYR_ENGINE_OK = 0,
    POTREBY_HYR_ENGINE_INVALID_ARGUMENT,
    POTREBY_HYR_ENGINE_NOT_INITIALIZED,
    POTREBY_HYR_ENGINE_STALE_MATCH,
    POTREBY_HYR_ENGINE_RUNTIME_ERROR,
    POTREBY_HYR_ENGINE_PRESENTATION_ERROR,
    POTREBY_HYR_ENGINE_BUFFER_TOO_SMALL
} PotrebyHyrEngineStatus;

/*
 * HYR owns the outer fixed-step clock and a render/query projection of the
 * two authoritative Potreby fighters. It never writes simulation state back
 * into Potreby and its AABB pairs are broad-phase evidence only.
 */
typedef struct PotrebyHyrEngine {
    HyrWorld world;
    HyrHandle fighter_entities[POTREBY_HYR_ENGINE_FIGHTERS];
    uint64_t last_match_step;
    size_t collision_pair_count;
    uint8_t initialized;
    uint8_t has_synced_match;
    uint8_t reserved[6];
} PotrebyHyrEngine;

typedef struct PotrebyHyrEngineReport {
    HyrReport clock;
    uint64_t world_state_hash;
    uint64_t synced_match_step;
    size_t collision_pair_count;
} PotrebyHyrEngineReport;

/*
 * Caller-owned atlas/clip data stays outside the runtime. The player cursor
 * is deterministic and advances only by authoritative Potreby ticks.
 */
typedef struct PotrebyHyrAnimationTrack {
    HyrPresentationAtlas atlas;
    const HyrPresentationClip *clip;
    HyrPresentationPlayer player;
    int32_t scale_x_q16;
    int32_t scale_y_q16;
    int16_t layer;
    uint8_t flip_x;
    uint8_t flip_y;
    uint32_t tint_argb;
    uint8_t initialized;
    uint8_t reserved[3];
} PotrebyHyrAnimationTrack;

PotrebyHyrEngineStatus potreby_hyr_engine_init(
    PotrebyHyrEngine *engine,
    uint64_t world_id
);

/* Call once per host frame. The returned step count is the work budget for
 * matching calls to potreby_match_step(); submit inputs before each step. */
PotrebyHyrEngineStatus potreby_hyr_engine_advance_clock(
    PotrebyHyrEngine *engine,
    uint64_t elapsed_ns,
    uint32_t max_steps,
    PotrebyHyrEngineReport *report_out
);

/* Refresh the HYR entity projection from Potreby's authoritative state. */
PotrebyHyrEngineStatus potreby_hyr_engine_sync_match(
    PotrebyHyrEngine *engine,
    const PotrebyMatch *match,
    PotrebyHyrEngineReport *report_out
);

/* Candidate pairs only; Potreby continues to adjudicate all combat contact. */
PotrebyHyrEngineStatus potreby_hyr_engine_collision_pairs(
    const PotrebyHyrEngine *engine,
    HyrPair *pairs,
    size_t pair_capacity,
    size_t *required_pairs_out
);

PotrebyHyrEngineStatus potreby_hyr_engine_render_software(
    const PotrebyHyrEngine *engine,
    HyrSurface target,
    HyrCamera camera,
    uint32_t clear_argb
);

PotrebyHyrEngineStatus potreby_hyr_animation_track_init(
    PotrebyHyrAnimationTrack *track,
    HyrPresentationAtlas atlas,
    const HyrPresentationClip *clip
);

PotrebyHyrEngineStatus potreby_hyr_animation_track_restart(
    PotrebyHyrAnimationTrack *track
);

PotrebyHyrEngineStatus potreby_hyr_animation_track_advance(
    PotrebyHyrAnimationTrack *track,
    uint32_t simulation_ticks,
    HyrPresentationEvent *events,
    size_t event_capacity,
    size_t *required_events_out
);

PotrebyHyrEngineStatus potreby_hyr_engine_render_atlas(
    const PotrebyMatch *match,
    const PotrebyHyrAnimationTrack tracks[POTREBY_HYR_ENGINE_FIGHTERS],
    HyrPresentationSurface target,
    HyrPresentationCamera camera,
    uint32_t clear_argb
);

const HyrWorld *potreby_hyr_engine_world(const PotrebyHyrEngine *engine);
const char *potreby_hyr_engine_status_name(PotrebyHyrEngineStatus status);

#ifdef __cplusplus
}
#endif

#endif
