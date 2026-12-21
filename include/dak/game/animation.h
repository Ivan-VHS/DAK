#ifndef DAK_GAME_ANIMATION_H
#define DAK_GAME_ANIMATION_H

#include "dak/game/engine.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_ANIMATION_ABI_MAJOR 1U
#define DAK_GAME_ANIMATION_ABI_MINOR 0U
#define DAK_GAME_ANIMATION_Q16_ONE UINT64_C(65536)
#define DAK_GAME_ANIMATION_MAX_RATE_Q16 (UINT64_C(16) * DAK_GAME_ANIMATION_Q16_ONE)

typedef enum DakGameAnimationLoopMode {
    DAK_GAME_ANIMATION_ONCE = 1,
    DAK_GAME_ANIMATION_LOOP = 2,
    DAK_GAME_ANIMATION_PING_PONG = 3
} DakGameAnimationLoopMode;

typedef enum DakGameAnimationBlendMode {
    DAK_GAME_ANIMATION_BLEND_NORMAL = 0,
    DAK_GAME_ANIMATION_BLEND_ADDITIVE = 1,
    DAK_GAME_ANIMATION_BLEND_MULTIPLY = 2,
    DAK_GAME_ANIMATION_BLEND_SCREEN = 3
} DakGameAnimationBlendMode;

typedef enum DakGameAnimationPhase {
    DAK_GAME_ANIMATION_PHASE_NEUTRAL = 0,
    DAK_GAME_ANIMATION_PHASE_ANTICIPATION = 1,
    DAK_GAME_ANIMATION_PHASE_STARTUP = 2,
    DAK_GAME_ANIMATION_PHASE_ACTIVE = 3,
    DAK_GAME_ANIMATION_PHASE_RECOVERY = 4,
    DAK_GAME_ANIMATION_PHASE_SETTLE = 5
} DakGameAnimationPhase;

enum {
    DAK_GAME_ANIMATION_FRAME_KEEP_SILHOUETTE = UINT16_C(1) << 0,
    DAK_GAME_ANIMATION_FRAME_DISABLE_SECONDARY_VFX = UINT16_C(1) << 1
};

/* A frame may be one full raster image, layered image parts, or both. */
typedef struct DakGameAnimationPart {
    uint64_t asset_id;
    uint32_t palette_id; /* zero inherits the frame palette */
    int32_t offset_x_q16;
    int32_t offset_y_q16;
    int32_t rotation_turns_q16;
    int32_t scale_x_q16;
    int32_t scale_y_q16;
    int32_t layer;
    uint16_t blend_mode;
    uint16_t flags;
} DakGameAnimationPart;

/*
 * Immutable frame metadata. support_x/y identify the point that must remain
 * attached to the actor's world anchor; draw_offset is visual-only.
 * Palette and animation phase are independent of the image asset identity.
 */
typedef struct DakGameAnimationFrame {
    uint64_t asset_id; /* zero when the frame is composed only from parts */
    const DakGameAnimationPart *parts;
    size_t part_count;
    uint32_t duration_ticks;
    uint32_t palette_id;
    int32_t support_x_q16;
    int32_t support_y_q16;
    int32_t draw_offset_x_q16;
    int32_t draw_offset_y_q16;
    int32_t root_motion_x_q16;
    int32_t root_motion_y_q16;
    int32_t layer;
    uint16_t phase;
    uint16_t flags;
} DakGameAnimationFrame;

/*
 * A clip is a read-only view into caller-owned frame memory. The catalog may
 * contain any number of clips; the runtime stores no global clip table and
 * imposes no fixed clip-count or frame-count ceiling.
 */
typedef struct DakGameAnimationClip {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint64_t clip_id;
    uint64_t total_duration_ticks;
    uint32_t loop_mode;
    uint32_t reserved;
    const DakGameAnimationFrame *frames;
    size_t frame_count;
} DakGameAnimationClip;

typedef struct DakGameAnimationPlayer {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint64_t clip_id;
    uint64_t loop_count;
    uint64_t frame_elapsed_q16;
    uint64_t playback_rate_q16;
    uint64_t frame_index;
    int32_t direction;
    uint32_t loop_mode;
    uint32_t initialized;
    uint32_t completed;
    uint32_t time_fraction_remainder;
    uint32_t reserved;
} DakGameAnimationPlayer;

typedef struct DakGameAnimationPose {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint64_t clip_id;
    uint64_t asset_id;
    uint64_t frame_index;
    const DakGameAnimationPart *parts;
    size_t part_count;
    uint32_t palette_id;
    int32_t support_x_q16;
    int32_t support_y_q16;
    int32_t draw_offset_x_q16;
    int32_t draw_offset_y_q16;
    int32_t root_motion_x_q16;
    int32_t root_motion_y_q16;
    int32_t layer;
    uint16_t phase;
    uint16_t flags;
    uint32_t completed;
    uint64_t loop_count;
} DakGameAnimationPose;

DakGameStatus dak_game_animation_clip_validate(const DakGameAnimationClip *clip);
DakGameStatus dak_game_animation_player_init(DakGameAnimationPlayer *player);
DakGameStatus dak_game_animation_play(
    DakGameAnimationPlayer *player,
    const DakGameAnimationClip *clip,
    uint64_t playback_rate_q16
);
DakGameStatus dak_game_animation_advance(
    DakGameAnimationPlayer *player,
    const DakGameAnimationClip *clip,
    uint64_t delta_ticks,
    uint64_t world_time_scale_q16,
    DakGameAnimationPose *pose_out
);
DakGameStatus dak_game_animation_collect_prefetch(
    const DakGameAnimationPlayer *player,
    const DakGameAnimationClip *clip,
    size_t lookahead_frames,
    uint64_t *asset_ids,
    size_t asset_capacity,
    size_t *required_count_out
);

#ifdef __cplusplus
}
#endif

#endif
