#include "potreby/combat.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int32_t px(uint32_t value)
{
    return (int32_t)(value * (uint32_t)POTREBY_Q16_ONE);
}

static void make_definitions(PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT])
{
    uint32_t index;
    memset(definitions, 0, sizeof(PotrebyFighterDef) * POTREBY_PLAYER_COUNT);

    (void)strncpy(definitions[0].id, "ivan", sizeof(definitions[0].id) - 1U);
    (void)strncpy(definitions[1].id, "mora", sizeof(definitions[1].id) - 1U);

    for (index = 0U; index < POTREBY_PLAYER_COUNT; ++index) {
        PotrebyFighterDef *definition = &definitions[index];
        definition->max_health = 100U;
        definition->hitstun_frames = 12U;
        definition->walk_speed_q16 = POTREBY_Q16_ONE;
        definition->body_width_q16 = px(28U);
        definition->body_height_q16 = px(48U);
        definition->move_count = 1U;
        definition->moves[0].move_id = 1U;
        definition->moves[0].startup_frames = 1U;
        definition->moves[0].active_frames = 2U;
        definition->moves[0].recovery_frames = 4U;
        definition->moves[0].damage = 12U;
        definition->moves[0].hitbox_offset_x_q16 = px(18U);
        definition->moves[0].hitbox_offset_y_q16 = px(12U);
        definition->moves[0].hitbox_width_q16 = px(44U);
        definition->moves[0].hitbox_height_q16 = px(20U);
    }
}

static void set_inputs(PotrebyMatch *match, uint32_t p1, uint32_t p2)
{
    assert(potreby_match_set_input(match, 0U, p1) == POTREBY_OK);
    assert(potreby_match_set_input(match, 1U, p2) == POTREBY_OK);
}

static void test_roster_is_exact(void)
{
    PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT];
    PotrebyMatch match;

    make_definitions(definitions);
    (void)strncpy(definitions[0].id, "boxer", sizeof(definitions[0].id) - 1U);
    assert(potreby_match_init(&match, definitions, 360U) == POTREBY_ROSTER_MISMATCH);
}

static void test_repeated_inputs_have_identical_digests(void)
{
    PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT];
    PotrebyMatch first;
    PotrebyMatch second;
    uint32_t tick;

    make_definitions(definitions);
    assert(potreby_match_init(&first, definitions, 780U) == POTREBY_OK);
    assert(potreby_match_init(&second, definitions, 780U) == POTREBY_OK);

    for (tick = 0U; tick < 180U; ++tick) {
        const uint32_t p1 = tick < 60U ? POTREBY_BUTTON_RIGHT
            : (tick == 72U ? POTREBY_BUTTON_ATTACK : 0U);
        const uint32_t p2 = tick < 60U ? POTREBY_BUTTON_LEFT
            : (tick == 95U ? POTREBY_BUTTON_BLOCK : 0U);
        uint64_t first_digest = 0U;
        uint64_t second_digest = 0U;

        set_inputs(&first, p1, p2);
        set_inputs(&second, p1, p2);
        assert(potreby_match_step(&first) == POTREBY_OK);
        assert(potreby_match_step(&second) == POTREBY_OK);
        assert(potreby_match_digest(&first, &first_digest) == POTREBY_OK);
        assert(potreby_match_digest(&second, &second_digest) == POTREBY_OK);
        assert(first_digest == second_digest);
    }
}

static void approach_to_range(PotrebyMatch *match)
{
    uint32_t tick;
    for (tick = 0U; tick < 60U; ++tick) {
        set_inputs(match, POTREBY_BUTTON_RIGHT, POTREBY_BUTTON_LEFT);
        assert(potreby_match_step(match) == POTREBY_OK);
    }
}

static void test_attack_deals_one_deterministic_hit(void)
{
    PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT];
    PotrebyMatch match;
    const PotrebyFighterState *mora;

    make_definitions(definitions);
    assert(potreby_match_init(&match, definitions, 360U) == POTREBY_OK);
    approach_to_range(&match);
    set_inputs(&match, POTREBY_BUTTON_ATTACK, 0U);
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(potreby_match_step(&match) == POTREBY_OK);
    mora = potreby_match_fighter(&match, 1U);
    assert(mora != NULL);
    assert(mora->health == 88U);
    assert(potreby_match_step(&match) == POTREBY_OK);
    mora = potreby_match_fighter(&match, 1U);
    assert(mora != NULL && mora->health == 88U);
}

static void test_block_prevents_damage(void)
{
    PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT];
    PotrebyMatch match;
    const PotrebyFighterState *mora;

    make_definitions(definitions);
    assert(potreby_match_init(&match, definitions, 360U) == POTREBY_OK);
    approach_to_range(&match);
    set_inputs(&match, POTREBY_BUTTON_ATTACK, POTREBY_BUTTON_BLOCK);
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(potreby_match_step(&match) == POTREBY_OK);
    mora = potreby_match_fighter(&match, 1U);
    assert(mora != NULL && mora->health == 100U);
}

static void test_invalid_button_bits_are_rejected(void)
{
    PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT];
    PotrebyMatch match;

    make_definitions(definitions);
    assert(potreby_match_init(&match, definitions, 360U) == POTREBY_OK);
    assert(potreby_match_set_input(&match, 0U, UINT32_C(0x80000000)) == POTREBY_INVALID_ARGUMENT);
}

int main(void)
{
    test_roster_is_exact();
    test_repeated_inputs_have_identical_digests();
    test_attack_deals_one_deterministic_hit();
    test_block_prevents_damage();
    test_invalid_button_bits_are_rejected();
    puts("Potreby combat tests passed.");
    return 0;
}
