#include "dak/game/animation.h"

#include <limits.h>
#include <string.h>

static int transform_valid(const DakGameAnimationTransform2D *value) {
    return value != NULL &&
           value->scale_x_q16 > 0 && value->scale_y_q16 > 0 &&
           value->scale_x_q16 <= DAK_GAME_ANIMATION_MAX_SCALE_Q16 &&
           value->scale_y_q16 <= DAK_GAME_ANIMATION_MAX_SCALE_Q16;
}

static int graph_valid(const DakGameAnimationGraph *graph) {
    return graph != NULL && graph->initialized == 1u &&
           graph->joints != NULL && graph->clips != NULL &&
           graph->states != NULL && graph->scratch_previous != NULL &&
           graph->scratch_current != NULL && graph->scratch_model != NULL &&
           graph->joint_count > 0u &&
           graph->joint_count <= DAK_GAME_ANIMATION_MAX_JOINTS &&
           graph->clip_count > 0u && graph->state_count > 0u;
}

static uint32_t find_state_index(const DakGameAnimationGraph *graph,
                                 uint32_t state_id) {
    uint32_t index;
    for (index = 0u; index < graph->state_count; ++index) {
        if (graph->states[index].state_id == state_id) return index;
    }
    return UINT32_MAX;
}

static uint32_t find_clip_index(const DakGameAnimationGraph *graph,
                                uint32_t state_id) {
    const uint32_t state_index = find_state_index(graph, state_id);
    return state_index == UINT32_MAX
        ? UINT32_MAX : graph->states[state_index].clip_index;
}

static int clip_valid(const DakGameAnimationClip *clip,
                      uint32_t joint_count) {
    size_t index;
    if (clip->clip_id == 0u || clip->duration_ticks == 0u ||
        clip->duration_ticks > (UINT64_MAX >> 16u) ||
        clip->looping > 1u || clip->reserved != 0u ||
        clip->keyframe_count > DAK_GAME_ANIMATION_MAX_KEYFRAMES ||
        (clip->keyframe_count != 0u && clip->keyframes == NULL)) {
        return 0;
    }
    for (index = 0u; index < clip->keyframe_count; ++index) {
        const DakGameAnimationKeyframe *frame = &clip->keyframes[index];
        if (frame->joint_index >= joint_count ||
            (clip->looping == 1u
                ? frame->tick >= clip->duration_ticks
                : frame->tick > clip->duration_ticks) ||
            !transform_valid(&frame->value)) {
            return 0;
        }
        if (index != 0u) {
            const DakGameAnimationKeyframe *previous = &clip->keyframes[index - 1u];
            if (previous->joint_index > frame->joint_index ||
                (previous->joint_index == frame->joint_index &&
                 previous->tick >= frame->tick)) {
                return 0;
            }
        }
    }
    return 1;
}

static int32_t lerp_q16(int32_t from, int32_t to, uint32_t weight_q16) {
    const int64_t delta = (int64_t)to - (int64_t)from;
    const int64_t result = (int64_t)from +
        (delta * (int64_t)weight_q16) / INT64_C(65536);
    return (int32_t)result;
}

static DakGameAnimationTransform2D blend_transform(
    const DakGameAnimationTransform2D *from,
    const DakGameAnimationTransform2D *to,
    uint32_t weight_q16
) {
    DakGameAnimationTransform2D value;
    value.x_q16 = lerp_q16(from->x_q16, to->x_q16, weight_q16);
    value.y_q16 = lerp_q16(from->y_q16, to->y_q16, weight_q16);
    value.scale_x_q16 = lerp_q16(from->scale_x_q16, to->scale_x_q16, weight_q16);
    value.scale_y_q16 = lerp_q16(from->scale_y_q16, to->scale_y_q16, weight_q16);
    return value;
}

static DakGameAnimationStatus sample_clip(
    const DakGameAnimationGraph *graph,
    uint32_t clip_index,
    uint64_t elapsed_ticks,
    DakGameAnimationTransform2D *pose
) {
    const DakGameAnimationClip *clip;
    uint64_t sample_tick;
    uint32_t joint_index;

    if (clip_index >= graph->clip_count) return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
    clip = &graph->clips[clip_index];
    sample_tick = clip->looping == 1u
        ? elapsed_ticks % clip->duration_ticks
        : (elapsed_ticks > clip->duration_ticks
            ? clip->duration_ticks : elapsed_ticks);

    for (joint_index = 0u; joint_index < graph->joint_count; ++joint_index) {
        const DakGameAnimationKeyframe *previous = NULL;
        const DakGameAnimationKeyframe *next = NULL;
        size_t frame_index;
        pose[joint_index] = graph->joints[joint_index].rest;

        for (frame_index = 0u; frame_index < clip->keyframe_count; ++frame_index) {
            const DakGameAnimationKeyframe *frame = &clip->keyframes[frame_index];
            if (frame->joint_index < joint_index) continue;
            if (frame->joint_index > joint_index) break;
            if (frame->tick <= sample_tick) {
                previous = frame;
            } else {
                next = frame;
                break;
            }
        }

        if (previous == NULL && next != NULL) {
            pose[joint_index] = next->value;
        } else if (previous != NULL && next == NULL) {
            pose[joint_index] = previous->value;
        } else if (previous != NULL && next != NULL) {
            const uint64_t span = next->tick - previous->tick;
            const uint64_t offset = sample_tick - previous->tick;
            const uint32_t weight_q16 = (uint32_t)((offset << 16u) / span);
            pose[joint_index] = blend_transform(
                &previous->value, &next->value, weight_q16);
        }
    }
    return DAK_GAME_ANIMATION_OK;
}

static DakGameAnimationStatus compose_model_pose(
    const DakGameAnimationGraph *graph,
    const DakGameAnimationTransform2D *local,
    DakGameAnimationTransform2D *model
) {
    uint32_t index;
    for (index = 0u; index < graph->joint_count; ++index) {
        const uint32_t parent = graph->joints[index].parent_joint;
        if (!transform_valid(&local[index])) return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
        if (parent == DAK_GAME_ANIMATION_ROOT) {
            model[index] = local[index];
        } else {
            const int64_t scaled_x =
                ((int64_t)model[parent].scale_x_q16 * local[index].x_q16) / 65536;
            const int64_t scaled_y =
                ((int64_t)model[parent].scale_y_q16 * local[index].y_q16) / 65536;
            const int64_t world_x = (int64_t)model[parent].x_q16 + scaled_x;
            const int64_t world_y = (int64_t)model[parent].y_q16 + scaled_y;
            const int64_t scale_x =
                ((int64_t)model[parent].scale_x_q16 * local[index].scale_x_q16) / 65536;
            const int64_t scale_y =
                ((int64_t)model[parent].scale_y_q16 * local[index].scale_y_q16) / 65536;
            if (world_x < INT32_MIN || world_x > INT32_MAX ||
                world_y < INT32_MIN || world_y > INT32_MAX ||
                scale_x <= 0 || scale_y <= 0 ||
                scale_x > DAK_GAME_ANIMATION_MAX_SCALE_Q16 ||
                scale_y > DAK_GAME_ANIMATION_MAX_SCALE_Q16) {
                return DAK_GAME_ANIMATION_NUMERIC_OVERFLOW;
            }
            model[index].x_q16 = (int32_t)world_x;
            model[index].y_q16 = (int32_t)world_y;
            model[index].scale_x_q16 = (int32_t)scale_x;
            model[index].scale_y_q16 = (int32_t)scale_y;
        }
    }
    return DAK_GAME_ANIMATION_OK;
}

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
) {
    uint32_t index;
    int initial_found = 0;
    if (graph == NULL || joints == NULL || clips == NULL || states == NULL ||
        scratch_previous == NULL || scratch_current == NULL || scratch_model == NULL ||
        joint_count == 0u || joint_count > DAK_GAME_ANIMATION_MAX_JOINTS ||
        clip_count == 0u || clip_count > DAK_GAME_ANIMATION_MAX_CLIPS ||
        state_count == 0u || state_count > DAK_GAME_ANIMATION_MAX_STATES ||
        transition_count > DAK_GAME_ANIMATION_MAX_TRANSITIONS ||
        (transition_count != 0u && transitions == NULL)) {
        return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
    }

    for (index = 0u; index < joint_count; ++index) {
        const uint32_t parent = joints[index].parent_joint;
        if (!transform_valid(&joints[index].rest) ||
            (parent != DAK_GAME_ANIMATION_ROOT && parent >= index)) {
            return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
        }
    }
    for (index = 0u; index < clip_count; ++index) {
        uint32_t other;
        if (!clip_valid(&clips[index], joint_count)) {
            return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
        }
        for (other = 0u; other < index; ++other) {
            if (clips[other].clip_id == clips[index].clip_id) {
                return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
            }
        }
    }
    for (index = 0u; index < state_count; ++index) {
        uint32_t other;
        if (states[index].state_id == 0u || states[index].clip_index >= clip_count) {
            return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
        }
        if (states[index].state_id == initial_state) initial_found = 1;
        for (other = 0u; other < index; ++other) {
            if (states[other].state_id == states[index].state_id) {
                return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
            }
        }
    }
    for (index = 0u; index < transition_count; ++index) {
        uint32_t other;
        const DakGameAnimationTransition *transition = &transitions[index];
        if (transition->from_state == 0u || transition->to_state == 0u ||
            transition->trigger_action == 0u || transition->reserved != 0u ||
            transition->blend_duration_ticks > DAK_GAME_ANIMATION_MAX_BLEND_TICKS ||
            transition->from_state == transition->to_state) {
            return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
        }
        {
            int from_found = 0;
            int to_found = 0;
            uint32_t state_index;
            for (state_index = 0u; state_index < state_count; ++state_index) {
                if (states[state_index].state_id == transition->from_state) from_found = 1;
                if (states[state_index].state_id == transition->to_state) to_found = 1;
            }
            if (!from_found || !to_found) return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
        }
        for (other = 0u; other < index; ++other) {
            if (transitions[other].from_state == transition->from_state &&
                transitions[other].trigger_action == transition->trigger_action) {
                return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
            }
        }
    }
    if (!initial_found) return DAK_GAME_ANIMATION_UNKNOWN_STATE;

    memset(graph, 0, sizeof(*graph));
    graph->joints = joints;
    graph->clips = clips;
    graph->states = states;
    graph->transitions = transitions;
    graph->scratch_previous = scratch_previous;
    graph->scratch_current = scratch_current;
    graph->scratch_model = scratch_model;
    graph->joint_count = joint_count;
    graph->clip_count = clip_count;
    graph->state_count = state_count;
    graph->transition_count = transition_count;
    graph->current_state = initial_state;
    graph->initialized = 1u;
    return DAK_GAME_ANIMATION_OK;
}

DakGameAnimationStatus dak_game_animation_play_state(
    DakGameAnimationGraph *graph,
    uint32_t state_id
) {
    if (!graph_valid(graph)) return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
    if (find_state_index(graph, state_id) == UINT32_MAX) {
        return DAK_GAME_ANIMATION_UNKNOWN_STATE;
    }
    graph->current_state = state_id;
    graph->previous_state = 0u;
    graph->current_elapsed_ticks = 0u;
    graph->previous_elapsed_ticks = 0u;
    graph->blend_elapsed_ticks = 0u;
    graph->blend_duration_ticks = 0u;
    graph->transition_active = 0u;
    return DAK_GAME_ANIMATION_OK;
}

DakGameAnimationStatus dak_game_animation_trigger(
    DakGameAnimationGraph *graph,
    uint32_t action_id
) {
    uint32_t index;
    if (!graph_valid(graph) || action_id == 0u) {
        return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
    }
    if (graph->transition_active == 1u) {
        return DAK_GAME_ANIMATION_TRANSITION_ACTIVE;
    }
    for (index = 0u; index < graph->transition_count; ++index) {
        const DakGameAnimationTransition *transition = &graph->transitions[index];
        if (transition->from_state == graph->current_state &&
            transition->trigger_action == action_id) {
            graph->previous_state = graph->current_state;
            graph->previous_elapsed_ticks = graph->current_elapsed_ticks;
            graph->current_state = transition->to_state;
            graph->current_elapsed_ticks = 0u;
            graph->blend_elapsed_ticks = 0u;
            graph->blend_duration_ticks = transition->blend_duration_ticks;
            graph->transition_active = transition->blend_duration_ticks != 0u ? 1u : 0u;
            if (graph->transition_active == 0u) {
                graph->previous_state = 0u;
                graph->previous_elapsed_ticks = 0u;
            }
            return DAK_GAME_ANIMATION_OK;
        }
    }
    return DAK_GAME_ANIMATION_NO_TRANSITION;
}

DakGameAnimationStatus dak_game_animation_advance(
    DakGameAnimationGraph *graph,
    uint64_t ticks
) {
    if (!graph_valid(graph)) return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
    if (ticks > UINT64_MAX - graph->current_elapsed_ticks) {
        return DAK_GAME_ANIMATION_TIME_OVERFLOW;
    }
    if (graph->transition_active == 1u &&
        ticks > UINT64_MAX - graph->previous_elapsed_ticks) {
        return DAK_GAME_ANIMATION_TIME_OVERFLOW;
    }
    graph->current_elapsed_ticks += ticks;
    if (graph->transition_active == 1u) {
        graph->previous_elapsed_ticks += ticks;
        if (ticks >= graph->blend_duration_ticks - graph->blend_elapsed_ticks) {
            graph->blend_elapsed_ticks = graph->blend_duration_ticks;
            graph->transition_active = 0u;
            graph->previous_state = 0u;
            graph->previous_elapsed_ticks = 0u;
        } else {
            graph->blend_elapsed_ticks += ticks;
        }
    }
    return DAK_GAME_ANIMATION_OK;
}

DakGameAnimationStatus dak_game_animation_evaluate(
    DakGameAnimationGraph *graph,
    DakGameAnimationTransform2D *local_pose,
    size_t local_capacity,
    DakGameAnimationTransform2D *model_pose,
    size_t model_capacity,
    size_t *required_joint_count_out
) {
    DakGameAnimationStatus status;
    uint32_t current_clip;
    uint32_t joint_index;
    if (!graph_valid(graph) || required_joint_count_out == NULL ||
        local_pose == NULL || model_pose == NULL || local_pose == model_pose) {
        return DAK_GAME_ANIMATION_INVALID_ARGUMENT;
    }
    *required_joint_count_out = graph->joint_count;
    if (local_capacity < graph->joint_count || model_capacity < graph->joint_count) {
        return DAK_GAME_ANIMATION_BUFFER_TOO_SMALL;
    }
    current_clip = find_clip_index(graph, graph->current_state);
    if (current_clip == UINT32_MAX) return DAK_GAME_ANIMATION_UNKNOWN_STATE;

    status = sample_clip(graph, current_clip, graph->current_elapsed_ticks,
                         graph->scratch_current);
    if (status != DAK_GAME_ANIMATION_OK) return status;

    if (graph->transition_active == 1u) {
        uint32_t previous_clip = find_clip_index(graph, graph->previous_state);
        uint32_t weight_q16;
        if (previous_clip == UINT32_MAX) return DAK_GAME_ANIMATION_UNKNOWN_STATE;
        status = sample_clip(graph, previous_clip, graph->previous_elapsed_ticks,
                             graph->scratch_previous);
        if (status != DAK_GAME_ANIMATION_OK) return status;
        weight_q16 = (uint32_t)((graph->blend_elapsed_ticks << 16u) /
                                graph->blend_duration_ticks);
        for (joint_index = 0u; joint_index < graph->joint_count; ++joint_index) {
            graph->scratch_previous[joint_index] = blend_transform(
                &graph->scratch_previous[joint_index],
                &graph->scratch_current[joint_index], weight_q16);
        }
    } else {
        memcpy(graph->scratch_previous, graph->scratch_current,
               (size_t)graph->joint_count * sizeof(*graph->scratch_previous));
    }

    status = compose_model_pose(graph, graph->scratch_previous, graph->scratch_model);
    if (status != DAK_GAME_ANIMATION_OK) return status;

    memcpy(local_pose, graph->scratch_previous,
           (size_t)graph->joint_count * sizeof(*local_pose));
    memcpy(model_pose, graph->scratch_model,
           (size_t)graph->joint_count * sizeof(*model_pose));
    return DAK_GAME_ANIMATION_OK;
}

uint32_t dak_game_animation_current_state(const DakGameAnimationGraph *graph) {
    return graph_valid(graph) ? graph->current_state : 0u;
}

const char *dak_game_animation_status_name(DakGameAnimationStatus status) {
    switch (status) {
    case DAK_GAME_ANIMATION_OK: return "ok";
    case DAK_GAME_ANIMATION_INVALID_ARGUMENT: return "invalid animation graph argument";
    case DAK_GAME_ANIMATION_CAPACITY_EXCEEDED: return "animation graph capacity exceeded";
    case DAK_GAME_ANIMATION_UNKNOWN_STATE: return "unknown animation state";
    case DAK_GAME_ANIMATION_NO_TRANSITION: return "no transition matches action";
    case DAK_GAME_ANIMATION_TRANSITION_ACTIVE: return "an animation transition is already active";
    case DAK_GAME_ANIMATION_NUMERIC_OVERFLOW: return "animation pose composition overflow";
    case DAK_GAME_ANIMATION_TIME_OVERFLOW: return "animation timeline overflow";
    case DAK_GAME_ANIMATION_BUFFER_TOO_SMALL: return "animation pose output buffer is too small";
    default: return "unknown animation status";
    }
}
