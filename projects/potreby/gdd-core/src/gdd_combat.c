#include "potreby/gdd_combat.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

#define POTREBY_GDD_ACTION_NONE UINT8_MAX
#define POTREBY_GDD_FLOW_INERTIA_BONUS 150U
#define POTREBY_GDD_REPEATED_INERTIA_DECAY 50U
#define POTREBY_GDD_STATIC_GUARD_PERMILLE 800U
#define POTREBY_GDD_MAX_INERTIA_PERMILLE 1000U
#define POTREBY_GDD_CLOSE_RANGE_UNITS 96U

static int action_valid(uint8_t action) {
    return action <= (uint8_t)POTREBY_GDD_ACTION_G;
}

static int fighter_valid(const PotrebyGddFighter *fighter) {
    uint32_t index;
    if (fighter == NULL || fighter->hp < 0 || fighter->hp > POTREBY_GDD_BASE_HP ||
        fighter->inertia_permille > POTREBY_GDD_MAX_INERTIA_PERMILLE ||
        fighter->guard_strength_permille > 1000U ||
        (fighter->last_action > (uint8_t)POTREBY_GDD_ACTION_G &&
         fighter->last_action != POTREBY_GDD_ACTION_NONE) ||
        fighter->static_warning > 1U || fighter->guard_broken > 1U ||
        fighter->in_flow > 1U || fighter->previous_clash > 1U ||
        fighter->history_count > 3U || fighter->mobility > POTREBY_GDD_MOBILITY_REBOUND) {
        return 0;
    }
    for (index = 0U; index < fighter->history_count; ++index) {
        if (!action_valid(fighter->history[index])) return 0;
    }
    return 1;
}

static void set_static_warning(PotrebyGddFighter *fighter) {
    fighter->static_warning = 1U;
    fighter->guard_strength_permille = POTREBY_GDD_STATIC_GUARD_PERMILLE;
    fighter->in_flow = 0U;
}

static void update_action_pattern(PotrebyGddFighter *fighter, uint8_t action) {
    uint8_t previous = fighter->last_action;
    if (previous == action) {
        if (fighter->same_action_streak < UINT8_MAX) ++fighter->same_action_streak;
        if (fighter->inertia_permille > POTREBY_GDD_REPEATED_INERTIA_DECAY) {
            fighter->inertia_permille = (uint16_t)(fighter->inertia_permille - POTREBY_GDD_REPEATED_INERTIA_DECAY);
        } else {
            fighter->inertia_permille = 0U;
        }
        fighter->in_flow = (uint8_t)(fighter->same_action_streak < 3U);
        if (fighter->same_action_streak == 3U && fighter->guard_broken == 0U) {
            set_static_warning(fighter);
        } else if (fighter->same_action_streak >= 4U) {
            fighter->guard_broken = 1U;
            fighter->guard_strength_permille = 0U;
            fighter->static_warning = 1U;
            fighter->in_flow = 0U;
        }
    } else {
        fighter->same_action_streak = 1U;
        fighter->idle_streak = 0U;
        fighter->in_flow = 1U;
        if (fighter->inertia_permille <= POTREBY_GDD_MAX_INERTIA_PERMILLE - POTREBY_GDD_FLOW_INERTIA_BONUS) {
            fighter->inertia_permille = (uint16_t)(fighter->inertia_permille + POTREBY_GDD_FLOW_INERTIA_BONUS);
        } else {
            fighter->inertia_permille = POTREBY_GDD_MAX_INERTIA_PERMILLE;
        }
        if (fighter->guard_broken == 0U) {
            fighter->static_warning = 0U;
            fighter->guard_strength_permille = 1000U;
        }
    }
    fighter->last_action = action;
}

static void append_history(PotrebyGddFighter *fighter, uint8_t action) {
    if (fighter->history_count < 3U) {
        fighter->history[fighter->history_count] = action;
        ++fighter->history_count;
    } else {
        fighter->history[0] = fighter->history[1];
        fighter->history[1] = fighter->history[2];
        fighter->history[2] = action;
    }
}

static void update_mobility(PotrebyGddFighter *fighter, uint8_t action, uint8_t had_clash) {
    const uint8_t count = fighter->history_count;
    fighter->mobility = (uint8_t)POTREBY_GDD_MOBILITY_GROUNDED;
    if (had_clash != 0U && action == (uint8_t)POTREBY_GDD_ACTION_G) {
        fighter->mobility = (uint8_t)POTREBY_GDD_MOBILITY_REBOUND;
    } else if (count >= 3U &&
               fighter->history[0] == (uint8_t)POTREBY_GDD_ACTION_K &&
               fighter->history[1] == (uint8_t)POTREBY_GDD_ACTION_G &&
               fighter->history[2] == (uint8_t)POTREBY_GDD_ACTION_P) {
        fighter->mobility = (uint8_t)POTREBY_GDD_MOBILITY_SIDE_ROLL;
    } else if (count >= 3U && fighter->in_flow != 0U &&
               fighter->history[0] == (uint8_t)POTREBY_GDD_ACTION_P &&
               fighter->history[1] == (uint8_t)POTREBY_GDD_ACTION_K &&
               fighter->history[2] == (uint8_t)POTREBY_GDD_ACTION_K) {
        fighter->mobility = (uint8_t)POTREBY_GDD_MOBILITY_HIGH_JUMP;
    } else if (count >= 2U &&
               fighter->history[count - 2U] == (uint8_t)POTREBY_GDD_ACTION_G &&
               (fighter->history[count - 1U] == (uint8_t)POTREBY_GDD_ACTION_P ||
                fighter->history[count - 1U] == (uint8_t)POTREBY_GDD_ACTION_K)) {
        fighter->mobility = (uint8_t)POTREBY_GDD_MOBILITY_SHORT_DODGE;
    }
}

static int32_t priority_score(
    const PotrebyGddFighter *fighter,
    uint8_t action,
    uint16_t distance_units) {
    int32_t score = 0;
    score += fighter->combo_hits > 0U ? 400 : 0;
    score += action == (uint8_t)POTREBY_GDD_ACTION_P ? 250 : 200;
    score += (int32_t)(((uint32_t)fighter->inertia_permille * 250U) / 1000U);
    score += fighter->mobility != (uint8_t)POTREBY_GDD_MOBILITY_GROUNDED ? 100 : 0;
    score += (int32_t)fighter->next_priority_bonus * 100;
    if (action == (uint8_t)POTREBY_GDD_ACTION_P && distance_units <= POTREBY_GDD_CLOSE_RANGE_UNITS) {
        score += 50;
    }
    return score;
}

static uint32_t scale_damage(
    const PotrebyGddFighter *attacker,
    const PotrebyGddFighter *defender,
    uint8_t action,
    uint8_t slot_index,
    uint8_t round_number,
    uint8_t attack_is_low,
    uint8_t attack_is_counter) {
    uint64_t damage;
    uint64_t fatigue_permille;
    if (action == (uint8_t)POTREBY_GDD_ACTION_P) damage = POTREBY_GDD_P_DAMAGE;
    else if (action == (uint8_t)POTREBY_GDD_ACTION_K) damage = POTREBY_GDD_K_DAMAGE;
    else return 0U;

    if (slot_index == 7U && attacker->combo_hits >= 4U) damage = (damage * 3U) / 2U;
    fatigue_permille = 1000U;
    if (round_number > 5U) fatigue_permille += (uint64_t)(round_number - 5U) * 50U;
    damage = (damage * fatigue_permille) / 1000U;
    if (attacker->guard_broken != 0U) damage = (damage * 900U) / 1000U;
    if (defender->static_warning != 0U && defender->guard_broken == 0U) damage = (damage * 135U) / 100U;
    if (defender->mobility == (uint8_t)POTREBY_GDD_MOBILITY_SHORT_DODGE && attack_is_counter != 0U) damage /= 2U;
    if (defender->mobility == (uint8_t)POTREBY_GDD_MOBILITY_HIGH_JUMP && attack_is_low != 0U) return 0U;
    return damage > (uint64_t)INT32_MAX ? (uint32_t)INT32_MAX : (uint32_t)damage;
}

static void apply_damage(PotrebyGddFighter *defender, uint32_t damage) {
    if (damage >= (uint32_t)defender->hp) defender->hp = 0;
    else defender->hp -= (int32_t)damage;
}

static int perfect_parry_window(
    uint8_t incoming_action,
    uint8_t slot_index,
    const PotrebyGddFighter *attacker) {
    return incoming_action == (uint8_t)POTREBY_GDD_ACTION_K &&
           (slot_index == 3U || slot_index == 7U || attacker->combo_hits >= 2U);
}

static uint8_t hitstop_for_combo(uint8_t combo_hits) {
    if (combo_hits >= 4U) return 12U;
    if (combo_hits >= 3U) return 8U;
    if (combo_hits == 2U) return 4U;
    return 2U;
}

void potreby_gdd_fighter_init(PotrebyGddFighter *fighter) {
    if (fighter == NULL) return;
    memset(fighter, 0, sizeof(*fighter));
    fighter->hp = POTREBY_GDD_BASE_HP;
    fighter->inertia_permille = 500U;
    fighter->guard_strength_permille = 1000U;
    fighter->last_action = POTREBY_GDD_ACTION_NONE;
}

void potreby_gdd_fighter_begin_round(PotrebyGddFighter *fighter) {
    if (!fighter_valid(fighter)) return;
    fighter->same_action_streak = 0U;
    fighter->idle_streak = 0U;
    fighter->static_warning = 0U;
    fighter->guard_broken = 0U;
    fighter->guard_strength_permille = 1000U;
    fighter->in_flow = 0U;
    fighter->combo_hits = 0U;
    fighter->last_action = POTREBY_GDD_ACTION_NONE;
    fighter->history_count = 0U;
    fighter->previous_clash = 0U;
    fighter->mobility = (uint8_t)POTREBY_GDD_MOBILITY_GROUNDED;
    fighter->next_priority_bonus = 0U;
    memset(fighter->history, 0, sizeof(fighter->history));
}

PotrebyGddStatus potreby_gdd_fighter_register_idle(PotrebyGddFighter *fighter) {
    if (fighter == NULL) return POTREBY_GDD_INVALID_ARGUMENT;
    if (!fighter_valid(fighter)) return POTREBY_GDD_INVALID_STATE;
    if (fighter->idle_streak < UINT8_MAX) ++fighter->idle_streak;
    if (fighter->idle_streak >= 3U && fighter->guard_broken == 0U) {
        set_static_warning(fighter);
    }
    return POTREBY_GDD_OK;
}

PotrebyGddStatus potreby_gdd_validate_queue(
    const uint8_t *actions, uint32_t count, uint8_t extended_mode) {
    uint32_t index;
    uint32_t expected;
    if (actions == NULL) return POTREBY_GDD_INVALID_ARGUMENT;
    if (extended_mode > 1U) return POTREBY_GDD_INVALID_ARGUMENT;
    expected = extended_mode != 0U ? POTREBY_GDD_EXTENDED_QUEUE_SIZE : POTREBY_GDD_STANDARD_QUEUE_SIZE;
    if (count != expected) return POTREBY_GDD_INVALID_STATE;
    for (index = 0U; index < count; ++index) {
        if (!action_valid(actions[index])) return POTREBY_GDD_INVALID_ACTION;
    }
    return POTREBY_GDD_OK;
}

PotrebyGddStatus potreby_gdd_resolve_cell(
    PotrebyGddFighter *p1,
    PotrebyGddFighter *p2,
    uint8_t p1_action,
    uint8_t p2_action,
    const PotrebyGddContext *context,
    PotrebyGddCellResult *result_out) {
    PotrebyGddFighter next_p1;
    PotrebyGddFighter next_p2;
    PotrebyGddCellResult result;
    int32_t p1_score;
    int32_t p2_score;
    int32_t difference;
    uint32_t damage;
    uint8_t p1_had_clash;
    uint8_t p2_had_clash;
    uint8_t attacker_action;
    uint8_t attack_is_low;
    uint8_t attack_is_counter;
    PotrebyGddFighter *attacker;
    PotrebyGddFighter *defender;

    if (p1 == NULL || p2 == NULL || context == NULL || result_out == NULL || p1 == p2) {
        return POTREBY_GDD_INVALID_ARGUMENT;
    }
    if (!action_valid(p1_action) || !action_valid(p2_action)) return POTREBY_GDD_INVALID_ACTION;
    if (!fighter_valid(p1) || !fighter_valid(p2) ||
        context->round_number == 0U || context->round_number > POTREBY_GDD_MAX_ROUNDS ||
        (context->queue_length != POTREBY_GDD_STANDARD_QUEUE_SIZE &&
         context->queue_length != POTREBY_GDD_EXTENDED_QUEUE_SIZE) ||
        context->slot_index >= context->queue_length ||
        context->p1_attack_is_low > 1U || context->p2_attack_is_low > 1U ||
        context->p1_is_counter > 1U || context->p2_is_counter > 1U) {
        return POTREBY_GDD_INVALID_STATE;
    }

    next_p1 = *p1;
    next_p2 = *p2;
    memset(&result, 0, sizeof(result));
    p1_had_clash = next_p1.previous_clash;
    p2_had_clash = next_p2.previous_clash;

    update_action_pattern(&next_p1, p1_action);
    update_action_pattern(&next_p2, p2_action);
    append_history(&next_p1, p1_action);
    append_history(&next_p2, p2_action);
    update_mobility(&next_p1, p1_action, p1_had_clash);
    update_mobility(&next_p2, p2_action, p2_had_clash);
    next_p1.previous_clash = 0U;
    next_p2.previous_clash = 0U;
    next_p1.idle_streak = 0U;
    next_p2.idle_streak = 0U;
    result.p1_animation_speed_permille = next_p1.in_flow != 0U ? 1150U : 1000U;
    result.p2_animation_speed_permille = next_p2.in_flow != 0U ? 1150U : 1000U;
    if (next_p1.guard_broken != 0U && p1->guard_broken == 0U) result.flags |= POTREBY_GDD_FLAG_P1_GUARD_BREAK;
    if (next_p2.guard_broken != 0U && p2->guard_broken == 0U) result.flags |= POTREBY_GDD_FLAG_P2_GUARD_BREAK;
    if (next_p1.mobility == (uint8_t)POTREBY_GDD_MOBILITY_SIDE_ROLL) result.flags |= POTREBY_GDD_FLAG_P1_SIDE_ROLL;
    if (next_p2.mobility == (uint8_t)POTREBY_GDD_MOBILITY_SIDE_ROLL) result.flags |= POTREBY_GDD_FLAG_P2_SIDE_ROLL;

    if (p1_action == (uint8_t)POTREBY_GDD_ACTION_G && p2_action == (uint8_t)POTREBY_GDD_ACTION_G) {
        next_p1.combo_hits = 0U;
        next_p2.combo_hits = 0U;
        result.outcome = (uint8_t)POTREBY_GDD_OUTCOME_DOUBLE_GUARD;
    } else if (p1_action == (uint8_t)POTREBY_GDD_ACTION_G && next_p1.guard_broken == 0U) {
        result.outcome = (uint8_t)POTREBY_GDD_OUTCOME_P2_BLOCKED;
        if (perfect_parry_window(p2_action, context->slot_index, &next_p2)) {
            result.flags |= POTREBY_GDD_FLAG_P1_PERFECT_PARRY;
            result.slowmo_ms = POTREBY_GDD_PERFECT_PARRY_SLOWMO_MS;
            next_p1.next_priority_bonus = (uint16_t)(next_p1.next_priority_bonus + 2U);
        }
        next_p2.combo_hits = 0U;
    } else if (p2_action == (uint8_t)POTREBY_GDD_ACTION_G && next_p2.guard_broken == 0U) {
        result.outcome = (uint8_t)POTREBY_GDD_OUTCOME_P1_BLOCKED;
        if (perfect_parry_window(p1_action, context->slot_index, &next_p1)) {
            result.flags |= POTREBY_GDD_FLAG_P2_PERFECT_PARRY;
            result.slowmo_ms = POTREBY_GDD_PERFECT_PARRY_SLOWMO_MS;
            next_p2.next_priority_bonus = (uint16_t)(next_p2.next_priority_bonus + 2U);
        }
        next_p1.combo_hits = 0U;
    } else {
        p1_score = priority_score(&next_p1, p1_action, context->distance_units);
        p2_score = priority_score(&next_p2, p2_action, context->distance_units);
        next_p1.next_priority_bonus = 0U;
        next_p2.next_priority_bonus = 0U;
        difference = p1_score - p2_score;
        if (difference == 0) {
            result.outcome = (uint8_t)POTREBY_GDD_OUTCOME_CLASH;
            result.hitstop_frames = 2U;
            next_p1.combo_hits = 0U;
            next_p2.combo_hits = 0U;
            next_p1.previous_clash = 1U;
            next_p2.previous_clash = 1U;
            if ((context->slot_index == 3U || context->slot_index == 7U) &&
                next_p1.in_flow != 0U && next_p2.in_flow != 0U) {
                result.flags |= POTREBY_GDD_FLAG_CRITICAL_CLASH | POTREBY_GDD_FLAG_SHOCKWAVE;
                result.slowmo_ms = POTREBY_GDD_CRITICAL_CLASH_SLOWMO_MS;
            }
        } else {
            attacker = difference > 0 ? &next_p1 : &next_p2;
            defender = difference > 0 ? &next_p2 : &next_p1;
            attacker_action = difference > 0 ? p1_action : p2_action;
            attack_is_low = difference > 0 ? context->p1_attack_is_low : context->p2_attack_is_low;
            attack_is_counter = difference > 0 ? context->p1_is_counter : context->p2_is_counter;
            damage = scale_damage(attacker, defender, attacker_action, context->slot_index,
                                  context->round_number, attack_is_low, attack_is_counter);
            if (defender->mobility == (uint8_t)POTREBY_GDD_MOBILITY_HIGH_JUMP && attack_is_low != 0U) {
                result.outcome = difference > 0 ? (uint8_t)POTREBY_GDD_OUTCOME_P2_EVADED
                                                : (uint8_t)POTREBY_GDD_OUTCOME_P1_EVADED;
            } else {
                apply_damage(defender, damage);
                result.damage_to_p1 = difference < 0 ? damage : 0U;
                result.damage_to_p2 = difference > 0 ? damage : 0U;
                result.outcome = difference > 0 ? (uint8_t)POTREBY_GDD_OUTCOME_P1_HIT
                                                : (uint8_t)POTREBY_GDD_OUTCOME_P2_HIT;
                if (defender->static_warning != 0U && defender->guard_broken == 0U) {
                    if (difference > 0) {
                        result.flags |= POTREBY_GDD_FLAG_P1_COUNTER;
                        result.p2_skip_next_slot = 1U;
                    } else {
                        result.flags |= POTREBY_GDD_FLAG_P2_COUNTER;
                        result.p1_skip_next_slot = 1U;
                    }
                }
                if (attacker->combo_hits < UINT8_MAX) ++attacker->combo_hits;
                defender->combo_hits = 0U;
                result.hitstop_frames = hitstop_for_combo(attacker->combo_hits);
            }
        }
    }

    *p1 = next_p1;
    *p2 = next_p2;
    *result_out = result;
    return POTREBY_GDD_OK;
}

PotrebyGddStatus potreby_gdd_match_result(
    int32_t p1_hp,
    int32_t p2_hp,
    uint32_t round_number,
    uint8_t *match_over_out,
    uint8_t *match_result_out) {
    PotrebyGddMatchResult match_result = POTREBY_GDD_MATCH_RUNNING;
    if (match_over_out == NULL || match_result_out == NULL) return POTREBY_GDD_INVALID_ARGUMENT;
    if (p1_hp < 0 || p1_hp > POTREBY_GDD_BASE_HP || p2_hp < 0 || p2_hp > POTREBY_GDD_BASE_HP ||
        round_number == 0U || round_number > POTREBY_GDD_MAX_ROUNDS) return POTREBY_GDD_INVALID_STATE;
    if (p1_hp == 0 && p2_hp == 0) match_result = POTREBY_GDD_MATCH_DRAW;
    else if (p1_hp == 0) match_result = POTREBY_GDD_MATCH_P2_WIN;
    else if (p2_hp == 0) match_result = POTREBY_GDD_MATCH_P1_WIN;
    else if (round_number == POTREBY_GDD_MAX_ROUNDS) {
        if (p1_hp > p2_hp) match_result = POTREBY_GDD_MATCH_P1_WIN;
        else if (p2_hp > p1_hp) match_result = POTREBY_GDD_MATCH_P2_WIN;
        else match_result = POTREBY_GDD_MATCH_DRAW;
    }
    *match_over_out = (uint8_t)(match_result != POTREBY_GDD_MATCH_RUNNING);
    *match_result_out = (uint8_t)match_result;
    return POTREBY_GDD_OK;
}

const char *potreby_gdd_status_name(PotrebyGddStatus status) {
    switch (status) {
        case POTREBY_GDD_OK: return "ok";
        case POTREBY_GDD_INVALID_ARGUMENT: return "invalid argument";
        case POTREBY_GDD_INVALID_ACTION: return "invalid action";
        case POTREBY_GDD_INVALID_STATE: return "invalid state";
        default: return "unknown status";
    }
}
