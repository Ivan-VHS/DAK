#include "dak/arcade1b/arcade1b.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static DakArcade1BLoopModifiers modifiers_default(void) {
    DakArcade1BLoopModifiers value = {
        DAK_ARCADE1B_Q16_ONE, DAK_ARCADE1B_Q16_ONE, 0U, 0U
    };
    return value;
}

static DakArcade1BFrameInput input_make(uint32_t pressed, uint32_t held,
                                         uint32_t hold_ticks) {
    DakArcade1BFrameInput value = {pressed, held, 1U, hold_ticks};
    return value;
}

static DakArcade1BProfile profile_make(void) {
    DakArcade1BProfile profile;
    dak_arcade1b_legacy_profile(&profile);
    profile.regen_per_loop = 2U;
    profile.lifesteal_permille = 1000U;
    profile.fuel_refill_units = 7U;
    profile.ghost_burnout_ticks = 4U;
    profile.pulse_anti_spam_ticks = 3U;
    profile.pulse_lockout_ticks = 5U;
    return profile;
}

static void test_layout_and_legacy_profile(void) {
    DakArcade1BProfile profile;
    assert(sizeof(DakArcade1BFrameInput) == 16U);
    assert(sizeof(DakArcade1BLoopModifiers) == 16U);
    assert(sizeof(DakArcade1BGameStatus) == 36U);
    assert(sizeof(DakArcade1BProfile) == 52U);
    assert(sizeof(DakArcade1BState) == 228U);
    assert(sizeof(DakArcade1BSnapshot) == 244U);
    assert(offsetof(DakArcade1BState, status) == 32U);
    assert(offsetof(DakArcade1BState, action_queue) == 112U);
    assert(offsetof(DakArcade1BState, profile) == 176U);

    dak_arcade1b_legacy_profile(&profile);
    assert(profile.base_hp == 50U);
    assert(profile.opponent_hp == 50U);
    assert(profile.multiplier_q16 == (uint32_t)DAK_ARCADE1B_LEGACY_MULTIPLIER_Q16);
    assert(profile.light_damage_min == 1U && profile.light_damage_max == 3U);
    assert(profile.heavy_damage_min == 3U && profile.heavy_damage_max == 10U);
    assert(profile.regen_per_loop == 0U);
    assert(profile.lifesteal_permille == 0U);
}

static void test_ten_action_queue_and_seeded_resolution(void) {
    DakArcade1BState left;
    DakArcade1BState right;
    DakArcade1BProfile profile = profile_make();
    DakArcade1BLoopModifiers modifiers = modifiers_default();
    DakArcade1BFrameInput empty = input_make(0U, 0U, 0U);
    uint32_t digest_left = 0U;
    uint32_t digest_right = 0U;
    uint64_t digest64_left = 0U;
    uint64_t digest64_right = 0U;
    uint32_t index;

    assert(dak_arcade1b_state_init(&left, DAK_ARCADE1B_PENDULUM_LATCH, 12345U,
                                  &profile) == DAK_ARCADE1B_OK);
    assert(dak_arcade1b_state_init(&right, DAK_ARCADE1B_PENDULUM_LATCH, 12345U,
                                  &profile) == DAK_ARCADE1B_OK);
    for (index = 0U; index < 10U; ++index) {
        const DakArcade1BAction action = (index % 3U == 0U)
            ? DAK_ARCADE1B_PUNCH
            : ((index % 3U == 1U) ? DAK_ARCADE1B_KICK : DAK_ARCADE1B_BLOCK);
        assert(dak_arcade1b_queue_action(&left, action) == DAK_ARCADE1B_OK);
        assert(dak_arcade1b_queue_action(&right, action) == DAK_ARCADE1B_OK);
    }
    assert(dak_arcade1b_queue_action(&left, DAK_ARCADE1B_PUNCH) ==
           DAK_ARCADE1B_QUEUE_FULL);
    for (index = 0U; index < 10U; ++index) {
        assert(dak_arcade1b_step(&left, &empty, &modifiers) == DAK_ARCADE1B_OK);
        assert(dak_arcade1b_step(&right, &empty, &modifiers) == DAK_ARCADE1B_OK);
    }
    assert(left.queue_cursor == 10U);
    assert(left.status.opponent_hp == right.status.opponent_hp);
    assert(left.rng_state == right.rng_state);
    assert(dak_arcade1b_state_digest(&left, &digest_left) == DAK_ARCADE1B_OK);
    assert(dak_arcade1b_state_digest(&right, &digest_right) == DAK_ARCADE1B_OK);
    assert(dak_arcade1b_state_digest64(&left, &digest64_left) == DAK_ARCADE1B_OK);
    assert(dak_arcade1b_state_digest64(&right, &digest64_right) == DAK_ARCADE1B_OK);
    assert(digest_left == digest_right);
    assert(digest64_left == digest64_right);
    assert(dak_arcade1b_queue_reset(&left) == DAK_ARCADE1B_OK);
    assert(left.queue_count == 0U && left.queue_cursor == 0U);
}

static void test_pendulum_just_hold_brake_and_loop_b_reverse(void) {
    DakArcade1BState state;
    DakArcade1BProfile profile = profile_make();
    DakArcade1BLoopModifiers modifiers = modifiers_default();
    DakArcade1BFrameInput frame;

    assert(dak_arcade1b_state_init(&state, DAK_ARCADE1B_PENDULUM_LATCH, 9U,
                                  &profile) == DAK_ARCADE1B_OK);
    frame = input_make(DAK_ARCADE1B_PRESS_ACTION | DAK_ARCADE1B_ON_BEAT, 0U, 0U);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.status.has_just_shield == 1U);
    assert(state.status.fuel_or_timer == 7U);
    assert(state.multiplier_q16 == DAK_ARCADE1B_LEGACY_MULTIPLIER_Q16 +
                                  2 * DAK_ARCADE1B_Q16_ONE);

    frame = input_make(0U, DAK_ARCADE1B_HELD_ACTION, 13U);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.pendulum_speed_q16 > 0);
    frame.hold_duration_ticks = 14U;
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.pendulum_speed_q16 == 0);

    frame = input_make(DAK_ARCADE1B_COMPLETE_LOOP, 0U, 0U);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.phase == DAK_ARCADE1B_FEVER);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.phase == DAK_ARCADE1B_LOOP_B);
    frame = input_make(DAK_ARCADE1B_PRESS_ACTION, 0U, 0U);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.pendulum_direction == -1);
}

static void test_phase_shift_layers_shield_and_ghost_burnout(void) {
    DakArcade1BState state;
    DakArcade1BProfile profile = profile_make();
    DakArcade1BLoopModifiers modifiers = modifiers_default();
    DakArcade1BFrameInput frame;

    assert(dak_arcade1b_state_init(&state, DAK_ARCADE1B_PHASE_SHIFT, 10U,
                                  &profile) == DAK_ARCADE1B_OK);
    frame = input_make(DAK_ARCADE1B_PRESS_ACTION | DAK_ARCADE1B_NEAR_OBSTACLE,
                       0U, 0U);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.phase_layer == 1U);
    assert(state.status.has_just_shield == 1U);
    frame = input_make(0U, DAK_ARCADE1B_HELD_GHOST, 4U);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.ghost_active == 0U);
    assert(state.ghost_meter == 0U);
}

static void test_pulse_vault_four_latches_master_lock_and_antispam(void) {
    DakArcade1BState state;
    DakArcade1BProfile profile = profile_make();
    DakArcade1BLoopModifiers modifiers = modifiers_default();
    DakArcade1BFrameInput frame;
    uint32_t index;

    assert(dak_arcade1b_state_init(&state, DAK_ARCADE1B_PULSE_VAULT, 11U,
                                  &profile) == DAK_ARCADE1B_OK);
    frame = input_make(DAK_ARCADE1B_COMPLETE_LOOP, 0U, 0U);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.phase == DAK_ARCADE1B_LOOP_B);
    for (index = 0U; index < 4U; ++index) {
        frame = input_make(DAK_ARCADE1B_PRESS_ACTION | DAK_ARCADE1B_ON_BEAT, 0U, 0U);
        assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
        if (index < 3U) {
            frame = input_make(0U, 0U, 0U);
            assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
            assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
        }
    }
    assert(state.pulse_latches == 4U);
    assert(state.pulse_master_lock == 1U);
    assert(state.status.completed_loop == 1U);

    assert(dak_arcade1b_state_init(&state, DAK_ARCADE1B_PULSE_VAULT, 12U,
                                  &profile) == DAK_ARCADE1B_OK);
    frame = input_make(DAK_ARCADE1B_PRESS_ACTION | DAK_ARCADE1B_ON_BEAT, 0U, 0U);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(dak_arcade1b_step(&state, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.pulse_latches == 0U);
    assert(state.status.lockout_remaining > 0U);
}

static void test_rollback_snapshot_roundtrip_crc_and_resimulation(void) {
    DakArcade1BState live;
    DakArcade1BState reference;
    DakArcade1BState corrected;
    DakArcade1BProfile profile = profile_make();
    DakArcade1BLoopModifiers modifiers = modifiers_default();
    DakArcade1BSnapshot at_t;
    DakArcade1BSnapshot corrupt;
    DakArcade1BFrameInput frame;
    uint32_t index;
    uint32_t digest_reference = 0U;
    uint32_t digest_replay = 0U;

    assert(dak_arcade1b_state_init(&live, DAK_ARCADE1B_PHASE_SHIFT, 20261218U,
                                  &profile) == DAK_ARCADE1B_OK);
    frame = input_make(DAK_ARCADE1B_PRESS_ACTION, 0U, 0U);
    for (index = 0U; index < 8U; ++index) {
        assert(dak_arcade1b_step(&live, &frame, &modifiers) == DAK_ARCADE1B_OK);
    }
    assert(dak_arcade1b_snapshot_capture(&live, &at_t) == DAK_ARCADE1B_OK);
    reference = live;
    corrected = live;

    for (index = 0U; index < 36U; ++index) {
        frame = input_make((index % 7U == 0U) ? DAK_ARCADE1B_PRESS_ACTION : 0U,
                           (index % 5U == 0U) ? DAK_ARCADE1B_HELD_GHOST : 0U,
                           (index % 5U == 0U) ? 2U : 0U);
        assert(dak_arcade1b_step(&reference, &frame, &modifiers) == DAK_ARCADE1B_OK);
    }
    assert(dak_arcade1b_state_digest(&reference, &digest_reference) == DAK_ARCADE1B_OK);
    assert(dak_arcade1b_snapshot_restore(&live, &at_t) == DAK_ARCADE1B_OK);
    for (index = 0U; index < 36U; ++index) {
        frame = input_make((index % 7U == 0U) ? DAK_ARCADE1B_PRESS_ACTION : 0U,
                           (index % 5U == 0U) ? DAK_ARCADE1B_HELD_GHOST : 0U,
                           (index % 5U == 0U) ? 2U : 0U);
        assert(dak_arcade1b_step(&live, &frame, &modifiers) == DAK_ARCADE1B_OK);
    }
    assert(dak_arcade1b_state_digest(&live, &digest_replay) == DAK_ARCADE1B_OK);
    assert(digest_reference == digest_replay);
    assert(memcmp(&reference, &live, sizeof(live)) == 0);

    corrupt = at_t;
    corrupt.state.ghost_meter ^= 1U;
    assert(dak_arcade1b_snapshot_restore(&corrected, &corrupt) ==
           DAK_ARCADE1B_SNAPSHOT_CORRUPT);
    assert(memcmp(&corrected, &at_t.state, sizeof(corrected)) == 0);

    /* Replay with a corrected input from T: the branch must be deterministic and distinct. */
    assert(dak_arcade1b_snapshot_restore(&corrected, &at_t) == DAK_ARCADE1B_OK);
    frame = input_make(DAK_ARCADE1B_PRESS_ACTION | DAK_ARCADE1B_NEAR_OBSTACLE, 0U, 0U);
    assert(dak_arcade1b_step(&corrected, &frame, &modifiers) == DAK_ARCADE1B_OK);
    assert(dak_arcade1b_state_digest(&corrected, &digest_replay) == DAK_ARCADE1B_OK);
    assert(digest_reference != digest_replay);
}

static void test_fixed_timestep_and_input_delay_phase_sweep(void) {
    const uint32_t delays[] = {0U, 1U, 2U, 4U};
    const uint32_t phases[] = {
        DAK_ARCADE1B_LOOP_A, DAK_ARCADE1B_FEVER, DAK_ARCADE1B_LOOP_B
    };
    DakArcade1BProfile profile = profile_make();
    DakArcade1BLoopModifiers modifiers = modifiers_default();
    uint32_t phase_index;
    uint32_t delay_index;

    for (phase_index = 0U; phase_index < 3U; ++phase_index) {
        for (delay_index = 0U; delay_index < 4U; ++delay_index) {
            DakArcade1BState state;
            uint32_t tick;
            assert(dak_arcade1b_state_init(&state, DAK_ARCADE1B_PULSE_VAULT,
                                           71U + phase_index, &profile) ==
                   DAK_ARCADE1B_OK);
            state.phase = phases[phase_index];
            state.status.phase = (uint8_t)phases[phase_index];
            for (tick = 0U; tick < delays[delay_index]; ++tick) {
                DakArcade1BFrameInput empty = input_make(0U, 0U, 0U);
                assert(dak_arcade1b_step(&state, &empty, &modifiers) == DAK_ARCADE1B_OK);
            }
            {
                DakArcade1BFrameInput action =
                    input_make(DAK_ARCADE1B_PRESS_ACTION | DAK_ARCADE1B_ON_BEAT, 0U, 0U);
                assert(dak_arcade1b_step(&state, &action, &modifiers) == DAK_ARCADE1B_OK);
            }
            assert(state.pulse_latches == 1U);
            assert(state.tick_index == delays[delay_index] + 1U);
        }
    }

    {
        DakArcade1BState state;
        DakArcade1BFrameInput invalid = input_make(0U, 0U, 0U);
        assert(dak_arcade1b_state_init(&state, DAK_ARCADE1B_PENDULUM_LATCH,
                                       72U, &profile) == DAK_ARCADE1B_OK);
        invalid.dt_ticks = 2U;
        assert(dak_arcade1b_step(&state, &invalid, &modifiers) ==
               DAK_ARCADE1B_INVALID_ARGUMENT);
        assert(state.tick_index == 0U);
    }
}

static void test_regeneration_only_after_full_loop(void) {
    DakArcade1BState state;
    DakArcade1BProfile profile = profile_make();
    DakArcade1BLoopModifiers modifiers = modifiers_default();
    DakArcade1BFrameInput complete = input_make(DAK_ARCADE1B_COMPLETE_LOOP, 0U, 0U);

    assert(dak_arcade1b_state_init(&state, DAK_ARCADE1B_PENDULUM_LATCH, 81U,
                                  &profile) == DAK_ARCADE1B_OK);
    state.status.player_hp = 45;
    assert(dak_arcade1b_step(&state, &complete, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.phase == DAK_ARCADE1B_FEVER && state.status.player_hp == 45);
    assert(dak_arcade1b_step(&state, &complete, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.phase == DAK_ARCADE1B_LOOP_B && state.status.player_hp == 45);
    assert(dak_arcade1b_step(&state, &complete, &modifiers) == DAK_ARCADE1B_OK);
    assert(state.phase == DAK_ARCADE1B_LOOP_A);
    assert(state.status.loop_index == 1U && state.status.player_hp == 47);
}

static void test_pendulum_overflow_is_atomic(void) {
    DakArcade1BState state;
    DakArcade1BProfile profile = profile_make();
    DakArcade1BLoopModifiers modifiers = modifiers_default();
    DakArcade1BFrameInput held = input_make(0U, DAK_ARCADE1B_HELD_ACTION, 0U);

    assert(dak_arcade1b_state_init(&state, DAK_ARCADE1B_PENDULUM_LATCH, 82U,
                                  &profile) == DAK_ARCADE1B_OK);
    state.pendulum_speed_q16 = INT32_MAX - 10;
    modifiers.speed_scale_q16 = DAK_ARCADE1B_Q16_ONE * 4;
    assert(dak_arcade1b_step(&state, &held, &modifiers) ==
           DAK_ARCADE1B_NUMERIC_OVERFLOW);
    assert(state.tick_index == 0U);
    assert(state.pendulum_speed_q16 == INT32_MAX - 10);
}

static void test_crc_and_xxhash_reference_vectors(void) {
    static const char value[] = "123456789";
    static const char empty[] = "";
    assert(dak_arcade1b_crc32(value, sizeof(value) - 1U) == UINT32_C(0xCBF43926));
    assert(dak_arcade1b_xxhash64(empty, 0U, 0U) == UINT64_C(0xEF46DB3751D8E999));
    assert(dak_arcade1b_xxhash64(NULL, 0U, 0U) == UINT64_C(0xEF46DB3751D8E999));
}

int main(void) {
    test_layout_and_legacy_profile();
    test_ten_action_queue_and_seeded_resolution();
    test_pendulum_just_hold_brake_and_loop_b_reverse();
    test_phase_shift_layers_shield_and_ghost_burnout();
    test_pulse_vault_four_latches_master_lock_and_antispam();
    test_rollback_snapshot_roundtrip_crc_and_resimulation();
    test_fixed_timestep_and_input_delay_phase_sweep();
    test_regeneration_only_after_full_loop();
    test_pendulum_overflow_is_atomic();
    test_crc_and_xxhash_reference_vectors();
    puts("DAK_ARCADE1B_DX_V1:PASS");
    return 0;
}
