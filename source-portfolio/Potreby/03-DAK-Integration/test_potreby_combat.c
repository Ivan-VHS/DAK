#include "dak/game/potreby_combat.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>


typedef struct Fixture {
    DakGameWorld world;
    DakGameWorldConfig config;
    DakGameEntitySlot entities[8];
    DakGameInputEvent inputs[8];
    DakGameEvent events[8];
    DakGameEntity p1;
    DakGameEntity p2;
    PotrebyMatch match;
    PotrebyStepReport report;
} Fixture;

static void fixture_init(Fixture *fixture, uint32_t fighter1, uint32_t fighter2) {
    DakGameTransform p1_transform = {0, 0, 0, DAK_GAME_ENGINE_Q16_ONE, DAK_GAME_ENGINE_Q16_ONE};
    DakGameTransform p2_transform = {DAK_GAME_ENGINE_Q16_ONE, 0, 0,
                                     DAK_GAME_ENGINE_Q16_ONE, DAK_GAME_ENGINE_Q16_ONE};
    memset(fixture, 0, sizeof(*fixture));
    fixture->config.struct_size = (uint32_t)sizeof(fixture->config);
    fixture->config.abi_major = DAK_GAME_ENGINE_ABI_MAJOR;
    fixture->config.abi_minor = DAK_GAME_ENGINE_ABI_MINOR;
    fixture->config.tick_rate_hz = POTREBY_COMBAT_TICK_HZ;
    fixture->config.max_substeps_per_advance = 8U;
    fixture->config.max_backlog_ticks = 16U;
    fixture->config.max_frame_delta_ns = DAK_GAME_ENGINE_MAX_FRAME_DELTA_NS;
    fixture->config.world_generation = 71U;
    assert(dak_game_world_init(&fixture->world, &fixture->config,
        fixture->entities, 8U, fixture->inputs, 8U, fixture->events, 8U) == DAK_GAME_OK);
    assert(dak_game_entity_create(&fixture->world, &fixture->p1) == DAK_GAME_OK);
    assert(dak_game_entity_create(&fixture->world, &fixture->p2) == DAK_GAME_OK);
    assert(dak_game_entity_set_transform(&fixture->world, fixture->p1, &p1_transform) == DAK_GAME_OK);
    assert(dak_game_entity_set_transform(&fixture->world, fixture->p2, &p2_transform) == DAK_GAME_OK);
    assert(potreby_match_init(&fixture->match, &fixture->world,
        fixture->p1, fighter1, fixture->p2, fighter2) == POTREBY_OK);
}

static PotrebyStatus advance(
    Fixture *fixture, uint32_t p1_action, uint32_t p2_action
) {
    DakGameAdvanceReport tick_report = {0};
    PotrebyInput p1 = {p1_action, 0U};
    PotrebyInput p2 = {p2_action, 0U};
    assert(dak_game_world_advance(&fixture->world, UINT64_C(16666667),
                                  &tick_report) == DAK_GAME_OK);
    assert(tick_report.steps_completed == 1U);
    return potreby_match_step(&fixture->match, &fixture->world, p1, p2,
                              &fixture->report);
}

static void test_original_roster_is_bounded_and_unique(void) {
    uint32_t index;
    for (index = 0U; index < potreby_fighter_count(); ++index) {
        const PotrebyFighterDefinition *fighter = potreby_fighter_at(index);
        uint32_t previous;
        assert(fighter != NULL);
        assert(fighter->name != NULL && fighter->role != NULL);
        assert(fighter->id != 0U);
        assert(fighter->max_health > 0U && fighter->max_stamina > 0U);
        assert(fighter->light.damage > 0U);
        assert(fighter->heavy.damage > fighter->light.damage);
        assert(fighter->special.damage > fighter->heavy.damage);
        for (previous = 0U; previous < index; ++previous) {
            assert(potreby_fighter_at(previous)->id != fighter->id);
        }
    }
    assert(potreby_fighter_count() == POTREBY_ARCHETYPE_COUNT);
    assert(potreby_fighter_at(POTREBY_ARCHETYPE_COUNT) == NULL);
    assert(potreby_fighter_by_id(1001U) == potreby_fighter_at(0U));
    assert(potreby_fighter_by_id(9999U) == NULL);
}

static void test_light_attack_resolves_after_startup_and_uses_engine_positions(void) {
    Fixture fixture;
    const int32_t initial_health = 960;
    fixture_init(&fixture, 1001U, 1002U);

    assert(advance(&fixture, POTREBY_ACTION_LIGHT, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert((fixture.report.flags & POTREBY_REPORT_P1_STARTED) != 0U);
    assert(fixture.report.p2_health == initial_health);
    assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert((fixture.report.flags & POTREBY_REPORT_P1_HIT) != 0U);
    assert(fixture.report.damage_to_p2 > 0U);
    assert(fixture.report.p2_health < initial_health);
}

static void test_guard_reduces_contact_damage_and_consumes_stamina(void) {
    Fixture fixture;
    const int32_t initial_health = 990;
    fixture_init(&fixture, 1001U, 1003U);

    assert(advance(&fixture, POTREBY_ACTION_LIGHT, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_GUARD) == POTREBY_OK);
    assert((fixture.report.flags & POTREBY_REPORT_P1_BLOCKED) != 0U);
    assert(fixture.report.damage_to_p2 > 0U);
    assert(fixture.report.damage_to_p2 < 52U);
    assert(fixture.report.p2_health > initial_health - 52);
    assert(fixture.report.p2_stamina < 110);
}

static void test_out_of_range_attack_is_a_whiff(void) {
    Fixture fixture;
    DakGameTransform far_transform = {9 * DAK_GAME_ENGINE_Q16_ONE, 0, 0,
        DAK_GAME_ENGINE_Q16_ONE, DAK_GAME_ENGINE_Q16_ONE};
    fixture_init(&fixture, 1001U, 1002U);
    assert(dak_game_entity_set_transform(&fixture.world, fixture.p2, &far_transform) == DAK_GAME_OK);

    assert(advance(&fixture, POTREBY_ACTION_LIGHT, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    assert((fixture.report.flags & POTREBY_REPORT_P1_WHIFF) != 0U);
    assert(fixture.report.damage_to_p2 == 0U);
    assert(fixture.report.p2_health == 960);
}

static void test_action_and_tick_validation_leave_match_unchanged(void) {
    Fixture fixture;
    PotrebyMatch before;
    PotrebyInput invalid = {99U, 0U};
    PotrebyInput neutral = {POTREBY_ACTION_NEUTRAL, 0U};
    DakGameAdvanceReport tick_report = {0};
    fixture_init(&fixture, 1001U, 1002U);
    before = fixture.match;

    assert(dak_game_world_advance(&fixture.world, UINT64_C(16666667),
                                  &tick_report) == DAK_GAME_OK);
    assert(potreby_match_step(&fixture.match, &fixture.world, invalid, neutral,
                              &fixture.report) == POTREBY_INVALID_ARGUMENT);
    assert(fixture.match.last_engine_tick == before.last_engine_tick);
    assert(fixture.match.player1.health == before.player1.health);

    assert(potreby_match_step(&fixture.match, &fixture.world,
        neutral, neutral, &fixture.report) == POTREBY_OK);
    before = fixture.match;
    assert(potreby_match_step(&fixture.match, &fixture.world,
        neutral, neutral, &fixture.report) == POTREBY_TICK_ORDER);
    assert(fixture.match.last_engine_tick == before.last_engine_tick);
}

static void test_round_and_match_progression_is_first_to_two(void) {
    Fixture fixture;
    uint32_t tick;
    fixture_init(&fixture, 1001U, 1002U);
    fixture.match.player2.health = 1;

    assert(advance(&fixture, POTREBY_ACTION_LIGHT, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    for (tick = 0U; tick < 3U; ++tick) {
        assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    }
    assert(fixture.match.round_over == 1U);
    assert(fixture.match.rounds_p1 == 1U);
    assert(fixture.report.winner == 1U);
    assert((fixture.report.flags & POTREBY_REPORT_ROUND_ENDED) != 0U);

    assert(potreby_match_next_round(&fixture.match) == POTREBY_OK);
    assert(fixture.match.round_index == 2U);
    assert(fixture.match.round_over == 0U);
    assert(fixture.match.player1.health == 930);
    assert(fixture.match.player2.health == 960);

    fixture.match.player2.health = 1;
    assert(advance(&fixture, POTREBY_ACTION_LIGHT, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    for (tick = 0U; tick < 3U; ++tick) {
        assert(advance(&fixture, POTREBY_ACTION_NEUTRAL, POTREBY_ACTION_NEUTRAL) == POTREBY_OK);
    }
    assert(fixture.match.match_over == 1U);
    assert(fixture.match.rounds_p1 == 2U);
    assert((fixture.report.flags & POTREBY_REPORT_MATCH_ENDED) != 0U);
    assert(potreby_match_next_round(&fixture.match) == POTREBY_MATCH_OVER);
}

static void test_world_generation_and_stale_fighter_handle_are_rejected(void) {
    Fixture fixture;
    DakGameAdvanceReport tick_report = {0};
    fixture_init(&fixture, 1001U, 1002U);
    assert(dak_game_entity_destroy(&fixture.world, fixture.p2) == DAK_GAME_OK);
    assert(dak_game_world_advance(&fixture.world, UINT64_C(16666667),
                                  &tick_report) == DAK_GAME_OK);
    assert(potreby_match_step(&fixture.match, &fixture.world,
        (PotrebyInput){0U, 0U}, (PotrebyInput){0U, 0U}, &fixture.report) ==
        POTREBY_STALE_ENTITY);
    assert(fixture.match.last_engine_tick == 0U);
}

int main(void) {
    assert(strcmp(potreby_status_name(POTREBY_OK), "ok") == 0);
    test_original_roster_is_bounded_and_unique();
    test_light_attack_resolves_after_startup_and_uses_engine_positions();
    test_guard_reduces_contact_damage_and_consumes_stamina();
    test_out_of_range_attack_is_a_whiff();
    test_action_and_tick_validation_leave_match_unchanged();
    test_round_and_match_progression_is_first_to_two();
    test_world_generation_and_stale_fighter_handle_are_rejected();
    puts("POTREBY_COMBAT_CORE: PASS");
    return 0;
}
