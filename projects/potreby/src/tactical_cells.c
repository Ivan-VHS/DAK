#include "potreby/tactical_cells.h"

#include <limits.h>
#include <string.h>

#define TACTICAL_ATTACK_BUTTONS ((uint16_t)(POTREBY_BUTTON_LIGHT | \
    POTREBY_BUTTON_HEAVY | POTREBY_BUTTON_SPECIAL))
#define TACTICAL_KNOWN_BUTTONS ((uint16_t)(POTREBY_BUTTON_LEFT | \
    POTREBY_BUTTON_RIGHT | POTREBY_BUTTON_LIGHT | POTREBY_BUTTON_HEAVY | \
    POTREBY_BUTTON_SPECIAL | POTREBY_BUTTON_GUARD | POTREBY_BUTTON_JUMP))

static uint32_t absolute_distance(int32_t left, int32_t right) {
    const int64_t delta = (int64_t)left - (int64_t)right;
    return (uint32_t)(delta < 0 ? -delta : delta);
}

PotrebyTacticalStatus potreby_tactical_plan_validate(const PotrebyTacticalPlan *plan) {
    if (plan == NULL) return POTREBY_TACTICAL_INVALID_ARGUMENT;
    for (uint8_t index = 0U; index < POTREBY_TACTICAL_CELL_COUNT; ++index) {
        if (plan->actions[index] > (uint8_t)POTREBY_TACTICAL_DEFEND) {
            return POTREBY_TACTICAL_INVALID_ARGUMENT;
        }
    }
    return POTREBY_TACTICAL_OK;
}

static uint16_t raw_cell_duration(uint64_t seed, uint8_t cell_index) {
    const uint64_t mixed = ((seed % UINT64_C(2147483647)) +
        ((uint64_t)cell_index + 1U) * UINT64_C(104729) + 1U) %
        UINT64_C(2147483647);
    const uint64_t spread = (mixed * UINT64_C(48271)) % UINT64_C(601);
    return (uint16_t)(POTREBY_TACTICAL_MIN_CELL_FRAMES + (uint32_t)spread);
}

PotrebyTacticalStatus potreby_tactical_schedule_build(
    uint64_t seed,
    uint32_t round_frames,
    PotrebyTacticalSchedule *schedule_out
) {
    uint32_t raw_total = 0U;
    uint32_t raw_extra_total;
    uint32_t extra_budget;
    PotrebyTacticalSchedule schedule;

    if (schedule_out == NULL ||
        round_frames < POTREBY_TACTICAL_MIN_ROUND_FRAMES ||
        round_frames > POTREBY_TACTICAL_MAX_ROUND_FRAMES) {
        return POTREBY_TACTICAL_INVALID_ARGUMENT;
    }

    memset(&schedule, 0, sizeof(schedule));
    schedule.seed = seed;
    schedule.round_frames = round_frames;
    for (uint8_t index = 0U; index < POTREBY_TACTICAL_CELL_COUNT; ++index) {
        schedule.cell_frames[index] = raw_cell_duration(seed, index);
        raw_total += schedule.cell_frames[index];
    }

    if (raw_total > round_frames) {
        raw_extra_total = raw_total -
            POTREBY_TACTICAL_CELL_COUNT * POTREBY_TACTICAL_MIN_CELL_FRAMES;
        extra_budget = round_frames -
            POTREBY_TACTICAL_CELL_COUNT * POTREBY_TACTICAL_MIN_CELL_FRAMES;
        if (raw_extra_total == 0U) return POTREBY_TACTICAL_INVALID_ARGUMENT;
        for (uint8_t index = 0U; index < POTREBY_TACTICAL_CELL_COUNT; ++index) {
            const uint32_t raw_extra =
                (uint32_t)schedule.cell_frames[index] - POTREBY_TACTICAL_MIN_CELL_FRAMES;
            const uint32_t scaled_extra = (uint32_t)(
                ((uint64_t)raw_extra * (uint64_t)extra_budget) / (uint64_t)raw_extra_total);
            schedule.cell_frames[index] =
                (uint16_t)(POTREBY_TACTICAL_MIN_CELL_FRAMES + scaled_extra);
        }
    }

    schedule.total_frames = 0U;
    for (uint8_t index = 0U; index < POTREBY_TACTICAL_CELL_COUNT; ++index) {
        schedule.total_frames += schedule.cell_frames[index];
    }
    if (potreby_tactical_schedule_validate(&schedule) != POTREBY_TACTICAL_OK) {
        return POTREBY_TACTICAL_INVALID_ARGUMENT;
    }
    *schedule_out = schedule;
    return POTREBY_TACTICAL_OK;
}

PotrebyTacticalStatus potreby_tactical_schedule_validate(
    const PotrebyTacticalSchedule *schedule
) {
    uint32_t total = 0U;
    if (schedule == NULL ||
        schedule->round_frames < POTREBY_TACTICAL_MIN_ROUND_FRAMES ||
        schedule->round_frames > POTREBY_TACTICAL_MAX_ROUND_FRAMES) {
        return POTREBY_TACTICAL_INVALID_ARGUMENT;
    }
    for (uint8_t index = 0U; index < POTREBY_TACTICAL_CELL_COUNT; ++index) {
        const uint16_t duration = schedule->cell_frames[index];
        if (duration < POTREBY_TACTICAL_MIN_CELL_FRAMES ||
            duration > POTREBY_TACTICAL_MAX_CELL_FRAMES) {
            return POTREBY_TACTICAL_INVALID_ARGUMENT;
        }
        total += duration;
    }
    if (total != schedule->total_frames || total > schedule->round_frames) {
        return POTREBY_TACTICAL_INVALID_ARGUMENT;
    }
    return POTREBY_TACTICAL_OK;
}

PotrebyTacticalStatus potreby_tactical_locate(
    const PotrebyTacticalSchedule *schedule,
    uint32_t round_frame,
    PotrebyTacticalLocation *location_out
) {
    uint32_t cell_start = 0U;
    if (location_out == NULL ||
        potreby_tactical_schedule_validate(schedule) != POTREBY_TACTICAL_OK) {
        return POTREBY_TACTICAL_INVALID_ARGUMENT;
    }
    if (round_frame >= schedule->total_frames) return POTREBY_TACTICAL_PLAN_COMPLETE;

    for (uint8_t index = 0U; index < POTREBY_TACTICAL_CELL_COUNT; ++index) {
        const uint32_t duration = schedule->cell_frames[index];
        if (round_frame < cell_start + duration) {
            const uint32_t elapsed = round_frame - cell_start;
            const uint32_t beat = (elapsed * POTREBY_TACTICAL_BEATS_PER_CELL) / duration;
            const uint32_t beat_start =
                (beat * duration) / POTREBY_TACTICAL_BEATS_PER_CELL;
            location_out->cell_index = index;
            location_out->beat_index = (uint8_t)beat;
            location_out->beat_frame = (uint16_t)(elapsed - beat_start);
            location_out->cell_elapsed_frames = elapsed;
            location_out->cell_remaining_frames = (uint16_t)(duration - elapsed);
            return POTREBY_TACTICAL_OK;
        }
        cell_start += duration;
    }
    return POTREBY_TACTICAL_PLAN_COMPLETE;
}

PotrebyTacticalStatus potreby_tactical_combo_match(
    const PotrebyTacticalPlan *plan,
    uint8_t cell_index,
    uint16_t confirmed_combo_hits,
    uint16_t combo_timer_frames,
    PotrebyTacticalCombo *combo_out
) {
    uint8_t left;
    uint8_t center;
    uint8_t right;
    if (combo_out == NULL || cell_index >= POTREBY_TACTICAL_CELL_COUNT ||
        potreby_tactical_plan_validate(plan) != POTREBY_TACTICAL_OK) {
        return POTREBY_TACTICAL_INVALID_ARGUMENT;
    }
    *combo_out = POTREBY_TACTICAL_COMBO_NONE;
    if (confirmed_combo_hits == 0U || combo_timer_frames == 0U) {
        return POTREBY_TACTICAL_OK;
    }

    left = plan->actions[(uint8_t)((cell_index + POTREBY_TACTICAL_CELL_COUNT - 1U) %
        POTREBY_TACTICAL_CELL_COUNT)];
    center = plan->actions[cell_index];
    right = plan->actions[(uint8_t)((cell_index + 1U) % POTREBY_TACTICAL_CELL_COUNT)];

    if (left == POTREBY_TACTICAL_HAND && center == POTREBY_TACTICAL_LEG &&
        right == POTREBY_TACTICAL_HAND) {
        *combo_out = POTREBY_TACTICAL_COMBO_HAND_LEG_HAND;
    } else if (left == POTREBY_TACTICAL_LEG && center == POTREBY_TACTICAL_HAND &&
        right == POTREBY_TACTICAL_LEG) {
        *combo_out = POTREBY_TACTICAL_COMBO_LEG_HAND_LEG;
    } else if (left == POTREBY_TACTICAL_DEFEND && center == POTREBY_TACTICAL_HAND &&
        right == POTREBY_TACTICAL_LEG) {
        *combo_out = POTREBY_TACTICAL_COMBO_DEFEND_HAND_LEG;
    } else if (left == POTREBY_TACTICAL_HAND && center == POTREBY_TACTICAL_HAND &&
        right == POTREBY_TACTICAL_HAND) {
        *combo_out = POTREBY_TACTICAL_COMBO_HAND_HAND_HAND;
    }
    return POTREBY_TACTICAL_OK;
}

static uint16_t tactical_input_mask(
    const PotrebyTacticalPlan *plan,
    const PotrebyTacticalSchedule *schedule,
    uint32_t tick,
    const PotrebyFighter *actor,
    const PotrebyFighter *opponent
) {
    PotrebyTacticalLocation location;
    PotrebyTacticalCombo combo = POTREBY_TACTICAL_COMBO_NONE;
    uint16_t buttons = 0U;
    uint32_t distance;
    uint16_t approach;
    uint16_t retreat;
    int can_attack;

    if (potreby_tactical_locate(schedule, tick, &location) != POTREBY_TACTICAL_OK) {
        return 0U;
    }
    distance = absolute_distance(actor->x_px, opponent->x_px);
    approach = actor->x_px <= opponent->x_px
        ? (uint16_t)POTREBY_BUTTON_RIGHT : (uint16_t)POTREBY_BUTTON_LEFT;
    retreat = actor->x_px <= opponent->x_px
        ? (uint16_t)POTREBY_BUTTON_LEFT : (uint16_t)POTREBY_BUTTON_RIGHT;
    can_attack = actor->state == POTREBY_STATE_IDLE &&
        actor->input_count < POTREBY_INPUT_BUFFER_CAPACITY;

    if (potreby_tactical_combo_match(plan, location.cell_index,
            actor->combo_hits, actor->combo_timer_frames, &combo) == POTREBY_TACTICAL_OK &&
        combo != POTREBY_TACTICAL_COMBO_NONE &&
        location.beat_index == POTREBY_TACTICAL_BEATS_PER_CELL - 1U &&
        location.beat_frame == 0U && can_attack != 0) {
        return (uint16_t)POTREBY_BUTTON_SPECIAL;
    }

    switch ((PotrebyTacticalAction)plan->actions[location.cell_index]) {
        case POTREBY_TACTICAL_HAND:
            if (distance > 135U) buttons = (uint16_t)(buttons | approach);
            if (distance < 72U && location.beat_frame == 0U &&
                location.beat_index % 4U == 3U) {
                buttons = (uint16_t)(buttons | retreat);
            }
            if (can_attack != 0 && location.beat_frame == 0U &&
                location.beat_index % 2U == 0U) {
                buttons = (uint16_t)(buttons | POTREBY_BUTTON_LIGHT);
            }
            if (distance > 260U && location.beat_frame == 0U &&
                ((uint32_t)location.beat_index + location.cell_index) % 5U == 0U &&
                actor->grounded != 0U && actor->state == POTREBY_STATE_IDLE) {
                buttons = (uint16_t)(buttons | POTREBY_BUTTON_JUMP);
            }
            break;
        case POTREBY_TACTICAL_LEG:
            if (distance > 185U) buttons = (uint16_t)(buttons | approach);
            if (can_attack != 0 && location.beat_frame == 0U &&
                location.beat_index % 3U == 0U) {
                buttons = (uint16_t)(buttons | POTREBY_BUTTON_HEAVY);
            }
            if (distance > 230U && location.beat_frame == 0U &&
                ((uint32_t)location.beat_index + location.cell_index) % 3U == 0U &&
                actor->grounded != 0U && actor->state == POTREBY_STATE_IDLE) {
                buttons = (uint16_t)(buttons | POTREBY_BUTTON_JUMP);
            }
            break;
        case POTREBY_TACTICAL_DEFEND: {
            const int evasive_beat = location.beat_frame == 0U &&
                ((uint32_t)location.beat_index + location.cell_index) % 5U == 0U &&
                distance < 240U && actor->grounded != 0U && actor->state == POTREBY_STATE_IDLE;
            if (evasive_beat != 0) {
                buttons = (uint16_t)(buttons | retreat | POTREBY_BUTTON_JUMP);
            } else if (opponent->state == POTREBY_STATE_STARTUP ||
                       opponent->state == POTREBY_STATE_ACTIVE || distance < 240U) {
                buttons = (uint16_t)(buttons | POTREBY_BUTTON_GUARD);
            } else {
                buttons = (uint16_t)(buttons | approach);
            }
            break;
        }
        default:
            break;
    }
    return (uint16_t)(buttons & TACTICAL_KNOWN_BUTTONS);
}

PotrebyTacticalStatus potreby_tactical_director_init(
    PotrebyTacticalDirector *director,
    const PotrebyMatch *match,
    const PotrebyTacticalPlan plans[POTREBY_FIGHTER_COUNT],
    uint64_t seed
) {
    PotrebyTacticalDirector initialized;
    if (director == NULL || match == NULL || plans == NULL ||
        match->magic != POTREBY_MATCH_MAGIC ||
        match->state != POTREBY_ROUND_FIGHTING ||
        match->round_frame > match->round_duration_frames ||
        match->round_duration_frames < POTREBY_TACTICAL_MIN_ROUND_FRAMES ||
        match->round_duration_frames > POTREBY_TACTICAL_MAX_ROUND_FRAMES ||
        match->arena_width_px < POTREBY_MIN_ARENA_WIDTH_PX ||
        match->arena_width_px > POTREBY_MAX_ARENA_WIDTH_PX) {
        return POTREBY_TACTICAL_INVALID_ARGUMENT;
    }
    if (potreby_tactical_plan_validate(&plans[0]) != POTREBY_TACTICAL_OK ||
        potreby_tactical_plan_validate(&plans[1]) != POTREBY_TACTICAL_OK) {
        return POTREBY_TACTICAL_INVALID_ARGUMENT;
    }
    memset(&initialized, 0, sizeof(initialized));
    initialized.plans[0] = plans[0];
    initialized.plans[1] = plans[1];
    if (potreby_tactical_schedule_build(seed, match->round_duration_frames,
            &initialized.schedule) != POTREBY_TACTICAL_OK) {
        return POTREBY_TACTICAL_INVALID_ARGUMENT;
    }
    initialized.next_step_index = match->step_index;
    initialized.initialized = 1U;
    *director = initialized;
    return POTREBY_TACTICAL_OK;
}

PotrebyTacticalStatus potreby_tactical_director_step(
    PotrebyTacticalDirector *director,
    PotrebyMatch *match
) {
    uint16_t buttons[POTREBY_FIGHTER_COUNT];
    PotrebyStatus input_status;
    if (director == NULL || match == NULL || director->initialized != 1U ||
        director->reserved[0] != 0U || director->reserved[1] != 0U ||
        director->reserved[1] != 0U ||
        potreby_tactical_schedule_validate(&director->schedule) != POTREBY_TACTICAL_OK ||
        potreby_tactical_plan_validate(&director->plans[0]) != POTREBY_TACTICAL_OK ||
        potreby_tactical_plan_validate(&director->plans[1]) != POTREBY_TACTICAL_OK ||
        match->magic != POTREBY_MATCH_MAGIC) {
        return POTREBY_TACTICAL_INVALID_ARGUMENT;
    }
    if (match->state != POTREBY_ROUND_FIGHTING) return POTREBY_TACTICAL_ROUND_FINISHED;
    if (match->step_index != director->next_step_index) return POTREBY_TACTICAL_STALE_TICK;
    director->last_step_submitted = 0U;
    if (director->next_step_index == UINT64_MAX) return POTREBY_TACTICAL_INVALID_ARGUMENT;
    if (match->hitstop_remaining > 0U) {
        ++director->next_step_index;
        return POTREBY_TACTICAL_OK;
    }
    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        if (match->fighters[index].last_input_sequence == UINT64_MAX) {
            return POTREBY_TACTICAL_INVALID_ARGUMENT;
        }
    }

    if (match->round_frame < director->schedule.total_frames) {
        buttons[0] = tactical_input_mask(&director->plans[0], &director->schedule,
            match->round_frame, &match->fighters[0], &match->fighters[1]);
        buttons[1] = tactical_input_mask(&director->plans[1], &director->schedule,
            match->round_frame, &match->fighters[1], &match->fighters[0]);
    } else {
        /* Release the previous cell's held buttons during any neutral tail. */
        buttons[0] = 0U;
        buttons[1] = 0U;
    }

    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const PotrebyFighter *fighter = &match->fighters[index];
        if (fighter->input_count >= POTREBY_INPUT_BUFFER_CAPACITY &&
            (buttons[index] & TACTICAL_ATTACK_BUTTONS) != 0U) {
            buttons[index] = (uint16_t)(buttons[index] & (uint16_t)~TACTICAL_ATTACK_BUTTONS);
        }
        if ((buttons[index] & (uint16_t)~TACTICAL_KNOWN_BUTTONS) != 0U) {
            return POTREBY_TACTICAL_INVALID_ARGUMENT;
        }
    }

    /* Preconditions are checked for both fighters before either input is committed. */
    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const uint64_t sequence = match->fighters[index].last_input_sequence + 1U;
        input_status = potreby_match_submit_input(match, index, sequence, buttons[index]);
        if (input_status != POTREBY_OK) return POTREBY_TACTICAL_INPUT_REJECTED;
        director->last_input_sequence[index] = sequence;
        director->last_input_buttons[index] = buttons[index];
    }
    ++director->next_step_index;
    director->last_step_submitted = 1U;
    return POTREBY_TACTICAL_OK;
}

const char *potreby_tactical_status_name(PotrebyTacticalStatus status) {
    switch (status) {
        case POTREBY_TACTICAL_OK: return "ok";
        case POTREBY_TACTICAL_INVALID_ARGUMENT: return "invalid_argument";
        case POTREBY_TACTICAL_ROUND_FINISHED: return "round_finished";
        case POTREBY_TACTICAL_PLAN_COMPLETE: return "plan_complete";
        case POTREBY_TACTICAL_STALE_TICK: return "stale_tick";
        case POTREBY_TACTICAL_INPUT_REJECTED: return "input_rejected";
        default: return "unknown";
    }
}
