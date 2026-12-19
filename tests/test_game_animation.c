#include "dak/game/animation.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>

static DakGameAnimationTransform2D tf(int32_t x, int32_t y,
                                      int32_t sx, int32_t sy) {
    DakGameAnimationTransform2D value = {x, y, sx, sy};
    return value;
}

static void test_keyframe_sampling_and_model_pose(void) {
    const DakGameAnimationJoint joints[2] = {
        {DAK_GAME_ANIMATION_ROOT,
         {0, 0, DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}},
        {0u,
         {DAK_GAME_ANIMATION_Q16_ONE, 0, DAK_GAME_ANIMATION_Q16_ONE,
          DAK_GAME_ANIMATION_Q16_ONE}}
    };
    const DakGameAnimationKeyframe frames[4] = {
        {0u, 0u, {0, 0, DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}},
        {0u, 10u, {10 * DAK_GAME_ANIMATION_Q16_ONE, 0,
                   DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}},
        {1u, 0u, {DAK_GAME_ANIMATION_Q16_ONE, 0,
                  DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}},
        {1u, 10u, {3 * DAK_GAME_ANIMATION_Q16_ONE, 0,
                   DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}}
    };
    const DakGameAnimationClip clips[1] = {
        {1u, 10u, 0u, 0u, frames, 4u}
    };
    const DakGameAnimationState states[1] = {{10u, 0u}};
    DakGameAnimationTransform2D scratch_a[2], scratch_b[2], scratch_model[2];
    DakGameAnimationTransform2D local[2], model[2];
    DakGameAnimationGraph graph;
    size_t required = 0u;

    assert(dak_game_animation_init(&graph, joints, 2u, clips, 1u, states, 1u,
                                   NULL, 0u, scratch_a, scratch_b, scratch_model,
                                   10u) == DAK_GAME_ANIMATION_OK);
    assert(dak_game_animation_advance(&graph, 5u) == DAK_GAME_ANIMATION_OK);
    assert(dak_game_animation_evaluate(&graph, local, 2u, model, 2u, &required) ==
           DAK_GAME_ANIMATION_OK);
    assert(required == 2u);
    assert(local[0].x_q16 == 5 * DAK_GAME_ANIMATION_Q16_ONE);
    assert(local[1].x_q16 == 2 * DAK_GAME_ANIMATION_Q16_ONE);
    assert(model[0].x_q16 == 5 * DAK_GAME_ANIMATION_Q16_ONE);
    assert(model[1].x_q16 == 7 * DAK_GAME_ANIMATION_Q16_ONE);
}

static void test_graph_transition_crossfade_and_action_routing(void) {
    const DakGameAnimationJoint joints[2] = {
        {DAK_GAME_ANIMATION_ROOT,
         {0, 0, DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}},
        {0u,
         {DAK_GAME_ANIMATION_Q16_ONE, 0, DAK_GAME_ANIMATION_Q16_ONE,
          DAK_GAME_ANIMATION_Q16_ONE}}
    };
    const DakGameAnimationKeyframe walk_frames[2] = {
        {0u, 0u, {0, 0, DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}},
        {0u, 10u, {10 * DAK_GAME_ANIMATION_Q16_ONE, 0,
                   DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}}
    };
    const DakGameAnimationKeyframe run_frames[2] = {
        {0u, 0u, {20 * DAK_GAME_ANIMATION_Q16_ONE, 0,
                  DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}},
        {0u, 10u, {30 * DAK_GAME_ANIMATION_Q16_ONE, 0,
                   DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}}
    };
    const DakGameAnimationClip clips[2] = {
        {1u, 10u, 0u, 0u, walk_frames, 2u},
        {2u, 10u, 0u, 0u, run_frames, 2u}
    };
    const DakGameAnimationState states[2] = {{100u, 0u}, {200u, 1u}};
    const DakGameAnimationTransition transitions[1] = {{100u, 7u, 200u, 0u, 4u}};
    DakGameAnimationTransform2D scratch_a[2], scratch_b[2], scratch_model[2];
    DakGameAnimationTransform2D local[2], model[2];
    DakGameAnimationGraph graph;
    size_t required = 0u;

    assert(dak_game_animation_init(&graph, joints, 2u, clips, 2u, states, 2u,
                                   transitions, 1u, scratch_a, scratch_b,
                                   scratch_model, 100u) == DAK_GAME_ANIMATION_OK);
    assert(dak_game_animation_trigger(&graph, 999u) == DAK_GAME_ANIMATION_NO_TRANSITION);
    assert(dak_game_animation_trigger(&graph, 7u) == DAK_GAME_ANIMATION_OK);
    assert(dak_game_animation_current_state(&graph) == 200u);
    assert(dak_game_animation_trigger(&graph, 7u) ==
           DAK_GAME_ANIMATION_TRANSITION_ACTIVE);

    assert(dak_game_animation_evaluate(&graph, local, 2u, model, 2u, &required) ==
           DAK_GAME_ANIMATION_OK);
    assert(local[0].x_q16 == 0);
    assert(dak_game_animation_advance(&graph, 2u) == DAK_GAME_ANIMATION_OK);
    assert(dak_game_animation_evaluate(&graph, local, 2u, model, 2u, &required) ==
           DAK_GAME_ANIMATION_OK);
    fprintf(stderr,
            "ANIM_DEBUG current=%u previous=%u current_ticks=%llu previous_ticks=%llu "
            "blend=%llu/%llu active=%u sampled_current_x=%d result_x=%d\\n",
            graph.current_state, graph.previous_state,
            (unsigned long long)graph.current_elapsed_ticks,
            (unsigned long long)graph.previous_elapsed_ticks,
            (unsigned long long)graph.blend_elapsed_ticks,
            (unsigned long long)graph.blend_duration_ticks,
            graph.transition_active, (int)graph.scratch_current[0].x_q16,
            (int)local[0].x_q16);
    assert(local[0].x_q16 == 12 * DAK_GAME_ANIMATION_Q16_ONE);
    assert(model[1].x_q16 == 13 * DAK_GAME_ANIMATION_Q16_ONE);

    assert(dak_game_animation_advance(&graph, 2u) == DAK_GAME_ANIMATION_OK);
    assert(dak_game_animation_evaluate(&graph, local, 2u, model, 2u, &required) ==
           DAK_GAME_ANIMATION_OK);
    assert(local[0].x_q16 == 24 * DAK_GAME_ANIMATION_Q16_ONE);
    assert(dak_game_animation_trigger(&graph, 7u) ==
           DAK_GAME_ANIMATION_NO_TRANSITION);
}

static void test_capacity_validation_and_time_overflow(void) {
    const DakGameAnimationJoint joints[1] = {
        {DAK_GAME_ANIMATION_ROOT,
         {0, 0, DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}}
    };
    const DakGameAnimationKeyframe frames[1] = {
        {0u, 0u, {0, 0, DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}}
    };
    const DakGameAnimationClip clips[1] = {{1u, 10u, 1u, 0u, frames, 1u}};
    const DakGameAnimationState states[1] = {{1u, 0u}};
    DakGameAnimationTransform2D scratch_a[1], scratch_b[1], scratch_model[1];
    DakGameAnimationTransform2D local[1] = {{111, 222, 333, 444}};
    DakGameAnimationTransform2D model[1] = {{555, 666, 777, 888}};
    DakGameAnimationGraph graph;
    size_t required = 0u;
    const DakGameAnimationJoint invalid_joints[1] = {
        {0u, {0, 0, DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}}
    };

    assert(dak_game_animation_init(&graph, invalid_joints, 1u, clips, 1u,
                                   states, 1u, NULL, 0u, scratch_a, scratch_b,
                                   scratch_model, 1u) ==
           DAK_GAME_ANIMATION_INVALID_ARGUMENT);
    assert(dak_game_animation_init(&graph, joints, 1u, clips, 1u, states, 1u,
                                   NULL, 0u, scratch_a, scratch_b, scratch_model,
                                   1u) == DAK_GAME_ANIMATION_OK);
    assert(dak_game_animation_evaluate(&graph, local, 0u, model, 1u, &required) ==
           DAK_GAME_ANIMATION_BUFFER_TOO_SMALL);
    assert(required == 1u);
    assert(local[0].x_q16 == 111 && model[0].x_q16 == 555);
    assert(dak_game_animation_advance(&graph, UINT64_MAX) ==
           DAK_GAME_ANIMATION_OK);
    assert(dak_game_animation_advance(&graph, 1u) ==
           DAK_GAME_ANIMATION_TIME_OVERFLOW);
    assert(dak_game_animation_play_state(&graph, 99u) ==
           DAK_GAME_ANIMATION_UNKNOWN_STATE);
}

static void test_looping_and_invalid_keyframe_order(void) {
    const DakGameAnimationJoint joints[1] = {
        {DAK_GAME_ANIMATION_ROOT,
         {0, 0, DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}}
    };
    const DakGameAnimationKeyframe ordered[2] = {
        {0u, 0u, {0, 0, DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}},
        {0u, 3u, {3 * DAK_GAME_ANIMATION_Q16_ONE, 0,
                  DAK_GAME_ANIMATION_Q16_ONE, DAK_GAME_ANIMATION_Q16_ONE}}
    };
    const DakGameAnimationKeyframe reversed[2] = {ordered[1], ordered[0]};
    const DakGameAnimationClip clip = {1u, 4u, 1u, 0u, ordered, 2u};
    const DakGameAnimationState state = {1u, 0u};
    DakGameAnimationTransform2D scratch_a[1], scratch_b[1], scratch_model[1];
    DakGameAnimationTransform2D local[1], model[1];
    DakGameAnimationGraph graph;
    size_t required = 0u;
    const DakGameAnimationClip invalid_clip = {1u, 4u, 1u, 0u, reversed, 2u};

    assert(dak_game_animation_init(&graph, joints, 1u, &invalid_clip, 1u,
                                   &state, 1u, NULL, 0u,
                                   scratch_a, scratch_b, scratch_model, 1u) ==
           DAK_GAME_ANIMATION_INVALID_ARGUMENT);
    assert(dak_game_animation_init(&graph, joints, 1u, &clip, 1u, &state, 1u,
                                   NULL, 0u, scratch_a, scratch_b, scratch_model,
                                   1u) == DAK_GAME_ANIMATION_OK);
    assert(dak_game_animation_advance(&graph, 5u) == DAK_GAME_ANIMATION_OK);
    assert(dak_game_animation_evaluate(&graph, local, 1u, model, 1u, &required) ==
           DAK_GAME_ANIMATION_OK);
    assert(local[0].x_q16 == DAK_GAME_ANIMATION_Q16_ONE);
}

int main(void) {
    test_keyframe_sampling_and_model_pose();
    test_graph_transition_crossfade_and_action_routing();
    test_capacity_validation_and_time_overflow();
    test_looping_and_invalid_keyframe_order();
    return 0;
}
