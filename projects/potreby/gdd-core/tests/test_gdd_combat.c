#include "potreby/gdd_combat.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static PotrebyGddContext context_for(uint8_t slot, uint8_t round) {
    PotrebyGddContext context;
    memset(&context, 0, sizeof(context));
    context.round_number = round;
    context.queue_length = POTREBY_GDD_STANDARD_QUEUE_SIZE;
    context.slot_index = slot;
    context.distance_units = 80U;
    context.p1_is_counter = 0U;
    context.p2_is_counter = 0U;
    return context;
}

static void resolve_ok(
    PotrebyGddFighter *p1, PotrebyGddFighter *p2,
    uint8_t a1, uint8_t a2, PotrebyGddContext context,
    PotrebyGddCellResult *result) {
    const PotrebyGddStatus status = potreby_gdd_resolve_cell(p1, p2, a1, a2, &context, result);
    assert(status == POTREBY_GDD_OK);
}

static void test_queue_contract(void) {
    uint8_t standard[8] = {0U, 1U, 2U, 0U, 1U, 2U, 0U, 1U};
    uint8_t extended[10] = {0U, 1U, 2U, 0U, 1U, 2U, 0U, 1U, 2U, 0U};
    assert(potreby_gdd_validate_queue(standard, 8U, 0U) == POTREBY_GDD_OK);
    assert(potreby_gdd_validate_queue(standard, 7U, 0U) == POTREBY_GDD_INVALID_STATE);
    assert(potreby_gdd_validate_queue(extended, 10U, 1U) == POTREBY_GDD_OK);
    extended[4] = 9U;
    assert(potreby_gdd_validate_queue(extended, 10U, 1U) == POTREBY_GDD_INVALID_ACTION);
    assert(potreby_gdd_validate_queue(NULL, 8U, 0U) == POTREBY_GDD_INVALID_ARGUMENT);
}

static void test_guard_blocks_every_attack(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(0U, 1U);
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_G, context, &result);
    assert(result.outcome == POTREBY_GDD_OUTCOME_P1_BLOCKED);
    assert(result.damage_to_p1 == 0U && result.damage_to_p2 == 0U);
    assert(p1.hp == POTREBY_GDD_BASE_HP && p2.hp == POTREBY_GDD_BASE_HP);

    potreby_gdd_fighter_begin_round(&p1);
    potreby_gdd_fighter_begin_round(&p2);
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_G, POTREBY_GDD_ACTION_P, context, &result);
    assert(result.outcome == POTREBY_GDD_OUTCOME_P2_BLOCKED);
    assert(result.damage_to_p1 == 0U && result.damage_to_p2 == 0U);
}

static void test_perfect_parry_and_slowmo(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(3U, 1U);
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_G, POTREBY_GDD_ACTION_K, context, &result);
    assert((result.flags & POTREBY_GDD_FLAG_P1_PERFECT_PARRY) != 0U);
    assert(result.slowmo_ms == POTREBY_GDD_PERFECT_PARRY_SLOWMO_MS);
    assert(p1.next_priority_bonus == 2U);
    assert(result.damage_to_p1 == 0U && result.damage_to_p2 == 0U);
}

static void test_static_warning_and_guard_break(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(0U, 1U);
    uint32_t slot;
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    for (slot = 0U; slot < 3U; ++slot) {
        context.slot_index = (uint8_t)slot;
        resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_G, context, &result);
    }
    assert(p2.static_warning == 1U);
    assert(p2.guard_strength_permille == 800U);
    context.slot_index = 3U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_G, context, &result);
    assert(p2.guard_broken == 1U);
    assert((result.flags & POTREBY_GDD_FLAG_P2_GUARD_BREAK) != 0U);
    context.slot_index = 4U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_G, context, &result);
    assert(result.damage_to_p2 > 0U);
}

static void test_switching_action_clears_warning(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(0U, 1U);
    uint32_t slot;
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    for (slot = 0U; slot < 3U; ++slot) {
        context.slot_index = (uint8_t)slot;
        resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_P, context, &result);
    }
    assert(p1.static_warning == 1U);
    context.slot_index = 3U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_G, POTREBY_GDD_ACTION_P, context, &result);
    assert(p1.static_warning == 0U);
    assert(p1.guard_broken == 0U);
    assert(p1.guard_strength_permille == 1000U);
}

static void test_damage_finisher_and_fatigue(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(0U, 1U);
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    p1.inertia_permille = 1000U;
    p2.inertia_permille = 0U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_P, context, &result);
    assert(result.damage_to_p2 == POTREBY_GDD_K_DAMAGE);

    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    p1.inertia_permille = 1000U;
    p2.inertia_permille = 0U;
    p1.combo_hits = 4U;
    context.slot_index = 7U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_P, context, &result);
    assert(result.damage_to_p2 == 112U);

    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    p1.inertia_permille = 1000U;
    p2.inertia_permille = 0U;
    context.slot_index = 0U;
    context.round_number = 6U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_P, context, &result);
    assert(result.damage_to_p2 == 78U);
}

static void test_short_dodge_halves_only_counter_damage(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(0U, 1U);
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_G, POTREBY_GDD_ACTION_G, context, &result);
    p2.combo_hits = 4U;
    context.slot_index = 1U;
    context.p2_is_counter = 1U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_K, context, &result);
    assert(p1.mobility == POTREBY_GDD_MOBILITY_SHORT_DODGE);
    assert(result.damage_to_p1 == 37U);

    potreby_gdd_fighter_begin_round(&p1);
    potreby_gdd_fighter_begin_round(&p2);
    context.slot_index = 0U;
    context.p2_is_counter = 0U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_G, POTREBY_GDD_ACTION_G, context, &result);
    p2.combo_hits = 4U;
    context.slot_index = 1U;
    context.p2_is_counter = 0U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_K, context, &result);
    assert(result.damage_to_p1 == 75U);
}

static void test_high_jump_avoids_low_attack(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(0U, 1U);
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_G, context, &result);
    context.slot_index = 1U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_G, context, &result);
    p2.combo_hits = 4U;
    context.slot_index = 2U;
    context.p2_attack_is_low = 1U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_P, context, &result);
    assert(p1.mobility == POTREBY_GDD_MOBILITY_HIGH_JUMP);
    assert(result.outcome == POTREBY_GDD_OUTCOME_P1_EVADED);
    assert(result.damage_to_p1 == 0U);
    assert(p1.hp == POTREBY_GDD_BASE_HP);
}

static void test_clash_rebound(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(0U, 1U);
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    p1.inertia_permille = 500U;
    p2.inertia_permille = 500U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_P, context, &result);
    assert(p1.previous_clash == 1U && p2.previous_clash == 1U);
    context.slot_index = 1U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_G, POTREBY_GDD_ACTION_G, context, &result);
    assert(p1.mobility == POTREBY_GDD_MOBILITY_REBOUND);
    assert(p2.mobility == POTREBY_GDD_MOBILITY_REBOUND);
}

static void test_static_counter_bonus_and_slot_skip(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(2U, 1U);
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    p1.inertia_permille = 1000U;
    p2.inertia_permille = 0U;
    p2.last_action = POTREBY_GDD_ACTION_P;
    p2.same_action_streak = 2U;
    p2.guard_strength_permille = 1000U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_P, context, &result);
    assert(result.damage_to_p2 == 101U);
    assert(result.p2_skip_next_slot == 1U);
    assert((result.flags & POTREBY_GDD_FLAG_P1_COUNTER) != 0U);
}

static void test_clash_and_critical_clash(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(0U, 1U);
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    p1.inertia_permille = 500U;
    p2.inertia_permille = 500U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_P, context, &result);
    assert(result.outcome == POTREBY_GDD_OUTCOME_CLASH);
    assert(result.damage_to_p1 == 0U && result.damage_to_p2 == 0U);

    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    p1.last_action = POTREBY_GDD_ACTION_G;
    p2.last_action = POTREBY_GDD_ACTION_G;
    p1.same_action_streak = 1U;
    p2.same_action_streak = 1U;
    p1.inertia_permille = 500U;
    p2.inertia_permille = 500U;
    context.slot_index = 7U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_P, context, &result);
    assert((result.flags & POTREBY_GDD_FLAG_CRITICAL_CLASH) != 0U);
    assert((result.flags & POTREBY_GDD_FLAG_SHOCKWAVE) != 0U);
    assert(result.slowmo_ms == POTREBY_GDD_CRITICAL_CLASH_SLOWMO_MS);
}

static void test_combo_mobility_sequences(void) {
    PotrebyGddFighter p1, p2;
    PotrebyGddCellResult result;
    PotrebyGddContext context = context_for(0U, 1U);
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_G, POTREBY_GDD_ACTION_G, context, &result);
    context.slot_index = 1U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_G, context, &result);
    assert(p1.mobility == POTREBY_GDD_MOBILITY_SHORT_DODGE);

    potreby_gdd_fighter_begin_round(&p1);
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_G, context, &result);
    context.slot_index = 2U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_G, POTREBY_GDD_ACTION_G, context, &result);
    context.slot_index = 3U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_G, context, &result);
    assert(p1.mobility == POTREBY_GDD_MOBILITY_SIDE_ROLL);
    assert((result.flags & POTREBY_GDD_FLAG_P1_SIDE_ROLL) != 0U);

    potreby_gdd_fighter_begin_round(&p1);
    context.slot_index = 0U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_P, POTREBY_GDD_ACTION_G, context, &result);
    context.slot_index = 1U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_G, context, &result);
    context.slot_index = 2U;
    resolve_ok(&p1, &p2, POTREBY_GDD_ACTION_K, POTREBY_GDD_ACTION_G, context, &result);
    assert(p1.mobility == POTREBY_GDD_MOBILITY_HIGH_JUMP);
}

static void test_idle_warning_and_round_cap(void) {
    PotrebyGddFighter fighter;
    uint8_t over = 0U, result = 0U;
    potreby_gdd_fighter_init(&fighter);
    assert(potreby_gdd_fighter_register_idle(&fighter) == POTREBY_GDD_OK);
    assert(potreby_gdd_fighter_register_idle(&fighter) == POTREBY_GDD_OK);
    assert(potreby_gdd_fighter_register_idle(&fighter) == POTREBY_GDD_OK);
    assert(fighter.static_warning == 1U);
    assert(potreby_gdd_match_result(400, 300, 9U, &over, &result) == POTREBY_GDD_OK);
    assert(over == 0U && result == POTREBY_GDD_MATCH_RUNNING);
    assert(potreby_gdd_match_result(400, 300, 10U, &over, &result) == POTREBY_GDD_OK);
    assert(over == 1U && result == POTREBY_GDD_MATCH_P1_WIN);
    assert(potreby_gdd_match_result(0, 0, 10U, &over, &result) == POTREBY_GDD_OK);
    assert(result == POTREBY_GDD_MATCH_DRAW);
}

static void test_invalid_call_is_transactional(void) {
    PotrebyGddFighter p1, p2, before1, before2;
    PotrebyGddCellResult result, before_result;
    PotrebyGddContext context = context_for(0U, 1U);
    potreby_gdd_fighter_init(&p1);
    potreby_gdd_fighter_init(&p2);
    memset(&result, 0xA5, sizeof(result));
    before1 = p1;
    before2 = p2;
    before_result = result;
    context.slot_index = 8U;
    assert(potreby_gdd_resolve_cell(&p1, &p2, POTREBY_GDD_ACTION_P,
                                    POTREBY_GDD_ACTION_G, &context, &result) == POTREBY_GDD_INVALID_STATE);
    assert(memcmp(&p1, &before1, sizeof(p1)) == 0);
    assert(memcmp(&p2, &before2, sizeof(p2)) == 0);
    assert(memcmp(&result, &before_result, sizeof(result)) == 0);
}

int main(void) {
    test_queue_contract();
    test_guard_blocks_every_attack();
    test_perfect_parry_and_slowmo();
    test_static_warning_and_guard_break();
    test_switching_action_clears_warning();
    test_damage_finisher_and_fatigue();
    test_short_dodge_halves_only_counter_damage();
    test_high_jump_avoids_low_attack();
    test_clash_rebound();
    test_static_counter_bonus_and_slot_skip();
    test_clash_and_critical_clash();
    test_combo_mobility_sequences();
    test_idle_warning_and_round_cap();
    test_invalid_call_is_transactional();
    puts("Potreby GDD combat profile: all checks passed");
    return 0;
}
