#ifndef DAK_GAME_ANIMATION_H
#define DAK_GAME_ANIMATION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_ANIMATION_ABI_VERSION 1u
#define DAK_GAME_ANIMATION_MAX_JOINTS 64u
#define DAK_GAME_ANIMATION_MAX_CLIPS 16u
#define DAK_GAME_ANIMATION_MAX_STATES 16u
#define DAK_GAME_ANIMATION_MAX_TRANSITIONS 64u
#define DAK_GAME_ANIMATION_MAX_KEYFRAMES 8192u
#define DAK_GAME_ANIMATION_MAX_BLEND_TICKS UINT32_MAX
#define DAK_GAME_ANIMATION_Q16_ONE INT32_C(65536)
#define DAK_GAME_ANIMATION_MAX_SCALE_Q16 (INT32_C(64) * DAK_GAME_ANIMATION_Q16_ONE)
#define DAK_GAME_ANIMATION_ROOT UINT32_MAX

typedef enum {
    DAK_GAME_ANIMATION_OK = 0,
    DAK_GAME_ANIMATION_INVALID_ARGUMENT = 1,
    DAK_GAME_ANIMATION_CAPACITY_EXCEEDED = 2,
    DAK_GAME_ANIMATION_UNKNOWN_STATE = 3,
    DAK_GAME_ANIMATION_NO_TRANSITION = 4,
    DAK_GAME_ANIMATION_TRANSITION_ACTIVE = 5,
    DAK_GAME_ANIMATION_NUMERIC_OVERFLOW = 6,
    DAK_GAME_ANIMATION_TIME_OVERFLOW = 7,
    DAK_GAME_ANIMATION_BUFFER_TOO_SMALL = 8
} DakGameAnimationStatus;

typedef struct {
    int32_t x_q16;
    int32_t y_q16;
    int32_t scale_x_q16;
    int32_t scale_y_q16;
} DakGameAnimationTransform2D;

typedef struct {
    uint32_t parent_joint;
    DakGameAnimationTransform2D rest;
} DakGameAnimationJoint;

typedef struct {
    uint32_t joint_index;
    uint64_t tick;
    DakGameAnimationTransform2D value;
} DakGameAnimationKeyframe;

typedef struct {
    uint32_t clip_id;
    uint64_t duration_ticks;
    uint32_t looping;
    uint32_t reserved;
    const DakGameAnimationKeyframe *keyframes;
    size_t keyframe_count;
} DakGameAnimationClip;

typedef struct {
    uint32_t state_id;
    uint32_t clip_index;
} DakGameAnimationState;

typedef struct {
    uint32_t from_state;
    uint32_t trigger_action;
    uint32_t to_state;
    uint32_t reserved;
    uint64_t blend_duration_ticks;
} DakGameAnimationTransition;

typedef struct {
    const DakGameAnimationJoint *joints;
    const DakGameAnimationClip *clips;
    const DakGameAnimationState *states;
    const DakGameAnimationTransition *transitions;
    DakGameAnimationTransform2D *scratch_previous;
    DakGameAnimationTransform2D *scratch_current;
    DakGameAnimationTransform2D *scratch_model;
    uint32_t joint_count;
    uint32_t clip_count;
    uint32_t state_count;
    uint32_t transition_count;
    uint32_t current_state;
    uint32_t previous_state;
    uint64_t current_elapsed_ticks;
    uint64_t previous_elapsed_ticks;
    uint64_t blend_elapsed_ticks;
    uint64_t blend_duration_ticks;
    uint32_t transition_active;
    uint32_t initialized;
} DakGameAnimationGraph;

DakGameAnimationStatus dak_game_animation_init(
    DakGameAnimationGraph *graph,
    const DakGameAnimationJoint *joints,
    uint32_t joint_count,
    const DakGameAnimationClip *clips,
    uint32_t clip_count,
    const DakGameAnimationState *states,
    uint32_t state_count,
    const DakGameAnimationTransition *transitions,
    uint32_t transition_count,
    DakGameAnimationTransform2D *scratch_previous,
    DakGameAnimationTransform2D *scratch_current,
    DakGameAnimationTransform2D *scratch_model,
    uint32_t initial_state
);
DakGameAnimationStatus dak_game_animation_play_state(
    DakGameAnimationGraph *graph,
    uint32_t state_id
);
DakGameAnimationStatus dak_game_animation_trigger(
    DakGameAnimationGraph *graph,
    uint32_t action_id
);
DakGameAnimationStatus dak_game_animation_advance(
    DakGameAnimationGraph *graph,
    uint64_t ticks
);
DakGameAnimationStatus dak_game_animation_evaluate(
    DakGameAnimationGraph *graph,
    DakGameAnimationTransform2D *local_pose,
    size_t local_capacity,
    DakGameAnimationTransform2D *model_pose,
    size_t model_capacity,
    size_t *required_joint_count_out
);
uint32_t dak_game_animation_current_state(const DakGameAnimationGraph *graph);
const char *dak_game_animation_status_name(DakGameAnimationStatus status);

#ifdef __cplusplus
}
#endif

#endif
