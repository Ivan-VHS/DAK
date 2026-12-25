#include "potreby/tactical_cells.h"

#include <assert.h>
#include <stdio.h>

static void test_plan_validation_and_neighbour_combos(void) {
    PotrebyTacticalPlan plan = {{0U, 1U, 0U, 2U, 1U, 0U, 2U, 0U}};
    PotrebyTacticalCombo combo = POTREBY_TACTICAL_COMBO_NONE;
    assert(potreby_tactical_plan_validate(&plan) == POTREBY_TACTICAL_OK);
    assert(potreby_tactical_combo_match(&plan, 1U, 1U, 24U, &combo) == POTREBY_TACTICAL_OK);
    assert(combo == POTREBY_TACTICAL_COMBO_HAND_LEG_HAND);
    assert(potreby_tactical_combo_match(&plan, 1U, 0U, 24U, &combo) == POTREBY_TACTICAL_OK);
    assert(combo == POTREBY_TACTICAL_COMBO_NONE);
    assert(potreby_tactical_combo_match(&plan, 1U, 1U, 0U, &combo) == POTREBY_TACTICAL_OK);
    assert(combo == POTREBY_TACTICAL_COMBO_NONE);

    plan.actions[7] = (uint8_t)POTREBY_TACTICAL_HAND;
    plan.actions[0] = (uint8_t)POTREBY_TACTICAL_LEG;
    plan.actions[1] = (uint8_t)POTREBY_TACTICAL_HAND;
    assert(potreby_tactical_combo_match(&plan, 0U, 1U, 24U, &combo) == POTREBY_TACTICAL_OK);
    assert(combo == POTREBY_TACTICAL_COMBO_HAND_LEG_HAND);

    plan.actions[4] = 3U;
    assert(potreby_tactical_plan_validate(&plan) == POTREBY_TACTICAL_INVALID_ARGUMENT);
}

static void test_schedule_is_seeded_bounded_and_fits_round(void) {
    PotrebyTacticalSchedule first;
    PotrebyTacticalSchedule second;
    assert(potreby_tactical_schedule_build(UINT64_C(12345), 99U * 60U, &first) == POTREBY_TACTICAL_OK);
    assert(potreby_tactical_schedule_build(UINT64_C(12345), 99U * 60U, &second) == POTREBY_TACTICAL_OK);
    assert(first.total_frames == second.total_frames);
    for (uint8_t index = 0U; index < POTREBY_TACTICAL_CELL_COUNT; ++index) {
        assert(first.cell_frames[index] == second.cell_frames[index]);
        assert(first.cell_frames[index] >= POTREBY_TACTICAL_MIN_CELL_FRAMES);
        assert(first.cell_frames[index] <= POTREBY_TACTICAL_MAX_CELL_FRAMES);
    }
    assert(first.total_frames <= 99U * 60U);
    assert(potreby_tactical_schedule_validate(&first) == POTREBY_TACTICAL_OK);
    assert(potreby_tactical_schedule_build(UINT64_C(12345), 39U * 60U, &second) ==
        POTREBY_TACTICAL_INVALID_ARGUMENT);
}

static void test_locate_returns_fifteen_beats_per_cell(void) {
    PotrebyTacticalSchedule schedule;
    PotrebyTacticalLocation location;
    assert(potreby_tactical_schedule_build(UINT64_C(7), 99U * 60U, &schedule) == POTREBY_TACTICAL_OK);
    assert(potreby_tactical_locate(&schedule, 0U, &location) == POTREBY_TACTICAL_OK);
    assert(location.cell_index == 0U && location.beat_index == 0U && location.beat_frame == 0U);
    for (uint8_t beat = 0U; beat < POTREBY_TACTICAL_BEATS_PER_CELL; ++beat) {
        const uint32_t frame = ((uint32_t)beat * schedule.cell_frames[0]) /
            POTREBY_TACTICAL_BEATS_PER_CELL;
        assert(potreby_tactical_locate(&schedule, frame, &location) == POTREBY_TACTICAL_OK);
        assert(location.cell_index == 0U);
        assert(location.beat_index == beat);
        assert(location.beat_frame == 0U);
    }
    assert(potreby_tactical_locate(&schedule, schedule.total_frames, &location) ==
        POTREBY_TACTICAL_PLAN_COMPLETE);
}

static void test_director_drives_jump_and_is_deterministic(void) {
    PotrebyMatch first;
    PotrebyMatch second;
    PotrebyTacticalDirector first_director;
    PotrebyTacticalDirector second_director;
    PotrebyTacticalPlan plans[POTREBY_FIGHTER_COUNT] = {
        {{0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U}},
        {{2U, 2U, 2U, 2U, 2U, 2U, 2U, 2U}}
    };
    assert(potreby_match_init_seeded(&first, "ivan", "mora", 960U, 99U, UINT64_C(0xACDC)) == POTREBY_OK);
    assert(potreby_match_init_seeded(&second, "ivan", "mora", 960U, 99U, UINT64_C(0xACDC)) == POTREBY_OK);
    assert(potreby_tactical_director_init(&first_director, &first, plans, UINT64_C(55)) ==
        POTREBY_TACTICAL_OK);
    assert(potreby_tactical_director_init(&second_director, &second, plans, UINT64_C(55)) ==
        POTREBY_TACTICAL_OK);

    for (uint32_t frame = 0U; frame < 120U; ++frame) {
        assert(potreby_tactical_director_step(&first_director, &first) == POTREBY_TACTICAL_OK);
        assert(potreby_tactical_director_step(&second_director, &second) == POTREBY_TACTICAL_OK);
        assert(potreby_match_step(&first) == POTREBY_OK);
        assert(potreby_match_step(&second) == POTREBY_OK);
        assert(potreby_match_state_digest(&first) == potreby_match_state_digest(&second));
        if (frame == 0U) {
            assert(first.fighters[0].y_px > 0);
            assert(first.fighters[0].grounded == 0U);
        }
    }
}


static void test_director_skips_input_submission_during_hitstop(void) {
    PotrebyMatch match;
    PotrebyTacticalDirector director;
    PotrebyTacticalPlan plans[POTREBY_FIGHTER_COUNT] = {
        {{0U, 1U, 0U, 1U, 0U, 1U, 0U, 1U}},
        {{2U, 2U, 2U, 2U, 2U, 2U, 2U, 2U}}
    };
    uint64_t sequence_before;
    uint32_t round_frame_before;
    assert(potreby_match_init(&match, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    assert(potreby_tactical_director_init(&director, &match, plans, UINT64_C(99)) ==
        POTREBY_TACTICAL_OK);
    match.hitstop_remaining = 2U;
    sequence_before = match.fighters[0].last_input_sequence;
    round_frame_before = match.round_frame;

    assert(potreby_tactical_director_step(&director, &match) == POTREBY_TACTICAL_OK);
    assert(match.fighters[0].last_input_sequence == sequence_before);
    assert(director.last_step_submitted == 0U);
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(match.round_frame == round_frame_before);
    assert(match.step_index == 1U);

    assert(potreby_tactical_director_step(&director, &match) == POTREBY_TACTICAL_OK);
    assert(match.fighters[0].last_input_sequence == sequence_before);
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(match.round_frame == round_frame_before);
    assert(match.step_index == 2U);

    assert(potreby_tactical_director_step(&director, &match) == POTREBY_TACTICAL_OK);
    assert(match.fighters[0].last_input_sequence == sequence_before + 1U);
    assert(director.last_step_submitted == 1U);
    assert(director.last_input_sequence[0] == match.fighters[0].last_input_sequence);
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(match.round_frame == round_frame_before + 1U);
}

static void test_director_rejects_stale_tick(void) {
    PotrebyMatch match;
    PotrebyTacticalDirector director;
    PotrebyTacticalPlan plans[POTREBY_FIGHTER_COUNT] = {
        {{0U, 1U, 0U, 1U, 0U, 1U, 0U, 1U}},
        {{2U, 2U, 2U, 2U, 2U, 2U, 2U, 2U}}
    };
    assert(potreby_match_init(&match, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    assert(potreby_tactical_director_init(&director, &match, plans, UINT64_C(1)) ==
        POTREBY_TACTICAL_OK);
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(potreby_tactical_director_step(&director, &match) == POTREBY_TACTICAL_STALE_TICK);
}

int main(void) {
    test_plan_validation_and_neighbour_combos();
    test_schedule_is_seeded_bounded_and_fits_round();
    test_locate_returns_fifteen_beats_per_cell();
    test_director_drives_jump_and_is_deterministic();
    test_director_skips_input_submission_during_hitstop();
    test_director_rejects_stale_tick();
    puts("POTREBY_TACTICAL_CELLS_V2:PASS");
    return 0;
}
