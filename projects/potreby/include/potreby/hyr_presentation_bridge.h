#ifndef POTREBY_HYR_PRESENTATION_BRIDGE_H
#define POTREBY_HYR_PRESENTATION_BRIDGE_H

#include "potreby/combat.h"
#include "reaper/hope_you_rise_presentation.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_HYR_PRESENTATION_ABI_MAJOR 1U
#define POTREBY_HYR_PRESENTATION_MOTION_COUNT 7U
#define POTREBY_HYR_PRESENTATION_INTERPOLATION_ONE UINT32_C(65536)

typedef enum PotrebyHyrStatus {
    POTREBY_HYR_OK = 0,
    POTREBY_HYR_INVALID_ARGUMENT,
    POTREBY_HYR_INVALID_ASSET,
    POTREBY_HYR_STALE_FRAME,
    POTREBY_HYR_CAPACITY_EXCEEDED,
    POTREBY_HYR_RENDER_FAILED
} PotrebyHyrStatus;

typedef enum PotrebyHyrMotion {
    POTREBY_HYR_MOTION_IDLE = 0,
    POTREBY_HYR_MOTION_WALK,
    POTREBY_HYR_MOTION_ATTACK_LIGHT,
    POTREBY_HYR_MOTION_ATTACK_HEAVY,
    POTREBY_HYR_MOTION_ATTACK_SPECIAL,
    POTREBY_HYR_MOTION_GUARD,
    POTREBY_HYR_MOTION_HIT_REACTION,
    POTREBY_HYR_MOTION_INVALID = 255
} PotrebyHyrMotion;

typedef struct PotrebyHyrFighterAssets {
    HyrPresentationAtlas atlas;
    HyrPresentationClip clips[POTREBY_HYR_PRESENTATION_MOTION_COUNT];
    int32_t scale_x_q16;
    int32_t scale_y_q16;
    int16_t layer;
    uint16_t reserved;
    uint32_t tint_argb;
} PotrebyHyrFighterAssets;

typedef struct PotrebyHyrTrack {
    HyrPresentationPlayer player;
    uint8_t motion;
    uint8_t initialized;
    uint16_t reserved;
} PotrebyHyrTrack;

/*
 * The bridge owns copies of the small asset descriptors, not their pixel or
 * frame storage. Atlas pixels and every clip's frame array must remain alive
 * and immutable until the bridge is no longer used.
 */
typedef struct PotrebyHyrPresentationBridge {
    PotrebyHyrFighterAssets assets[POTREBY_FIGHTER_COUNT];
    PotrebyHyrTrack tracks[POTREBY_FIGHTER_COUNT];
    uint64_t frame_index;
    uint32_t magic;
    uint32_t reserved;
} PotrebyHyrPresentationBridge;

PotrebyHyrMotion potreby_hyr_presentation_motion_for_fighter(
    const PotrebyFighterSnapshot *fighter);

PotrebyHyrStatus potreby_hyr_presentation_init(
    PotrebyHyrPresentationBridge *bridge,
    const PotrebyHyrFighterAssets assets[POTREBY_FIGHTER_COUNT],
    const PotrebyMatchSnapshot *snapshot);

/*
 * Advance both fighter tracks atomically from the authoritative Potreby
 * simulation frame. Hitstop freezes frame_index and therefore freezes clips.
 * The v1 bridge accepts clips without frame events until a host effect router
 * exists; this keeps frame events from being silently discarded.
 */
PotrebyHyrStatus potreby_hyr_presentation_advance(
    PotrebyHyrPresentationBridge *bridge,
    const PotrebyMatchSnapshot *snapshot);

PotrebyHyrStatus potreby_hyr_presentation_render(
    const PotrebyHyrPresentationBridge *bridge,
    const PotrebyMatchSnapshot *snapshot,
    uint32_t interpolation_alpha_q16,
    HyrPresentationSurface target,
    HyrPresentationCamera camera,
    uint32_t clear_argb);

const char *potreby_hyr_presentation_status_name(PotrebyHyrStatus status);

#ifdef __cplusplus
}
#endif

#endif
