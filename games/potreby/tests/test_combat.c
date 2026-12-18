#include "potreby/combat.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct RenderFixture {
    DakGameWorld world;
    DakGameWorldConfig config;
    DakGameEntitySlot entities[4];
    DakGameInputEvent inputs[4];
    DakGameEvent events[8];
    DakGameEntity fighters[POTREBY_FIGHTER_COUNT];
} RenderFixture;

static void test_roster_contains_only_ivan_and_mora(void) {
    const PotrebyFighterDefinition *ivan = potreby_fighter_find("ivan");
    const PotrebyFighterDefinition *mora = potreby_fighter_find("mora");
    assert(ivan != NULL && mora != NULL);
    assert(strcmp(ivan->display_name, "Ivan") == 0);
    assert(strcmp(mora->display_name, "Mora") == 0);
    assert(potreby_fighter_find("unknown") == NULL);
    assert(potreby_fighter_definition_validate(ivan) == POTREBY_OK);
    assert(potreby_fighter_definition_validate(mora) == POTREBY_OK);
}

static void test_match_uses_fixed_60_hz_and_bounded_round_timer(void) {
    PotrebyMatch match;
    PotrebyMatchSnapshot snapshot;
    assert(POTREBY_FRAME_RATE_HZ == 60U);
    assert(potreby_match_init(&match, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);
    assert(snapshot.timer_frames == 5940U);
    assert(snapshot.round_duration_frames == 5940U);
    assert(snapshot.fighters[0].x_px < snapshot.fighters[1].x_px);
    assert(snapshot.fighters[0].facing == 1);
    assert(snapshot.fighters[1].facing == -1);
}

static void test_invalid_arena_and_duplicate_fighters_are_rejected(void) {
    PotrebyMatch match;
    assert(potreby_match_init(&match, "ivan", "mora", 120U, 99U) == POTREBY_INVALID_ARGUMENT);
    assert(potreby_match_init(&match, "ivan", "ivan", 960U, 99U) == POTREBY_INVALID_ARGUMENT);
    assert(potreby_match_init(&match, "missing", "mora", 960U, 99U) == POTREBY_INVALID_DEFINITION);
}

static void test_input_sequence_and_sixteen_slot_buffer_are_bounded(void) {
    PotrebyMatch match;
    assert(potreby_match_init(&match, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    assert(potreby_match_submit_input(&match, 0U, 1U, POTREBY_BUTTON_LIGHT) == POTREBY_OK);
    assert(potreby_match_submit_input(&match, 0U, 1U, 0U) == POTREBY_STALE_SEQUENCE);
    assert(potreby_match_submit_input(&match, 0U, 2U, 0U) == POTREBY_OK);
    for (uint64_t attack_index = 0U; attack_index < 15U; ++attack_index) {
        const uint64_t attack_sequence = 3U + attack_index * 2U;
        assert(potreby_match_submit_input(&match, 0U, attack_sequence, POTREBY_BUTTON_HEAVY) == POTREBY_OK);
        assert(potreby_match_submit_input(&match, 0U, attack_sequence + 1U, 0U) == POTREBY_OK);
    }
    assert(potreby_match_submit_input(&match, 0U, 33U, POTREBY_BUTTON_SPECIAL) == POTREBY_INPUT_BUFFER_FULL);
}

static void submit_press(PotrebyMatch *match, uint8_t player, uint64_t *sequence, uint16_t button) {
    assert(potreby_match_submit_input(match, player, (*sequence)++, button) == POTREBY_OK);
    assert(potreby_match_submit_input(match, player, (*sequence)++, 0U) == POTREBY_OK);
}

static void test_ivan_light_attack_uses_startup_active_recovery_and_hurtbox(void) {
    PotrebyMatch match;
    PotrebyMatchSnapshot snapshot;
    uint64_t sequence = 1U;
    assert(potreby_match_init(&match, "ivan", "mora", 400U, 99U) == POTREBY_OK);
    match.fighters[0].x_px = 140;
    match.fighters[1].x_px = 190;
    submit_press(&match, 0U, &sequence, POTREBY_BUTTON_LIGHT);

    for (uint32_t frame = 0U; frame < 4U; ++frame) {
        assert(potreby_match_step(&match) == POTREBY_OK);
    }
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);
    assert(snapshot.fighters[0].state == POTREBY_STATE_ACTIVE);
    assert(snapshot.fighters[0].hitbox.width > 0);
    assert(snapshot.fighters[1].health == snapshot.fighters[1].max_health);

    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);
    assert(snapshot.fighters[1].health < snapshot.fighters[1].max_health);
    assert(snapshot.fighters[1].state == POTREBY_STATE_HITSTUN);
    assert(match.fighters[1].state_frames == 0U);
    assert(match.fighters[0].state_frames == 0U);
    assert(match.fighters[1].x_px > 190);
    assert(snapshot.fighters[0].combo_hits == 1U);
    assert(snapshot.fighters[0].has_active_hitbox == 0U);
}


static void test_hitstop_freezes_timer_and_hitstun_keeps_full_frame_count(void) {
    PotrebyMatch match;
    uint64_t sequence = 1U;
    assert(potreby_match_init(&match, "ivan", "mora", 400U, 99U) == POTREBY_OK);
    match.fighters[0].x_px = 140;
    match.fighters[1].x_px = 190;
    submit_press(&match, 0U, &sequence, POTREBY_BUTTON_LIGHT);
    for (uint32_t frame = 0U; frame < 5U; ++frame) {
        assert(potreby_match_step(&match) == POTREBY_OK);
    }
    assert(match.fighters[1].state == POTREBY_STATE_HITSTUN);
    assert(match.fighters[1].state_frames == 0U);
    assert(match.hitstop_remaining == 3U);
    {
        const uint32_t timer_before_hitstop = match.timer_frames;
        for (uint32_t frame = 0U; frame < 3U; ++frame) {
            assert(potreby_match_step(&match) == POTREBY_OK);
        }
        assert(match.timer_frames == timer_before_hitstop);
    }
    for (uint32_t frame = 0U; frame < 16U; ++frame) {
        assert(potreby_match_step(&match) == POTREBY_OK);
        assert(match.fighters[1].state == POTREBY_STATE_HITSTUN);
    }
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(match.fighters[1].state == POTREBY_STATE_IDLE);
}

static void test_guard_uses_blockstun_and_nonlethal_chip_damage(void) {
    PotrebyMatch match;
    PotrebyMatchSnapshot snapshot;
    uint64_t sequence = 1U;
    assert(potreby_match_init(&match, "ivan", "mora", 400U, 99U) == POTREBY_OK);
    match.fighters[0].x_px = 140;
    match.fighters[1].x_px = 190;
    match.fighters[1].health = 1U;
    submit_press(&match, 0U, &sequence, POTREBY_BUTTON_LIGHT);
    assert(potreby_match_submit_input(&match, 1U, 1U, POTREBY_BUTTON_GUARD) == POTREBY_OK);
    for (uint32_t frame = 0U; frame < 5U; ++frame) {
        assert(potreby_match_step(&match) == POTREBY_OK);
    }
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);
    assert(snapshot.fighters[1].health == 1U);
    assert(snapshot.fighters[1].state == POTREBY_STATE_BLOCKSTUN);
    assert(match.fighters[0].combo_hits == 0U);
}

static void test_hitbox_miss_does_not_damage_and_input_buffer_expires(void) {
    PotrebyMatch match;
    PotrebyMatchSnapshot snapshot;
    uint64_t sequence = 1U;
    assert(potreby_match_init(&match, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    match.fighters[0].x_px = 100;
    match.fighters[1].x_px = 820;
    match.fighters[0].state = POTREBY_STATE_RECOVERY;
    match.fighters[0].current_move = POTREBY_MOVE_HEAVY;
    submit_press(&match, 0U, &sequence, POTREBY_BUTTON_SPECIAL);
    for (uint32_t frame = 0U; frame < 20U; ++frame) {
        assert(potreby_match_step(&match) == POTREBY_OK);
    }
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);
    assert(snapshot.fighters[1].health == snapshot.fighters[1].max_health);
    assert(snapshot.fighters[0].state == POTREBY_STATE_IDLE);
    assert(match.fighters[0].input_count == 0U);
}

static void test_two_active_attacks_can_trade_on_the_same_frame(void) {
    PotrebyMatch match;
    PotrebyMatchSnapshot snapshot;
    uint64_t sequence_one = 1U;
    uint64_t sequence_two = 1U;
    assert(potreby_match_init(&match, "ivan", "mora", 400U, 99U) == POTREBY_OK);
    match.fighters[0].x_px = 140;
    match.fighters[1].x_px = 190;
    (void)sequence_one;
    (void)sequence_two;
    match.fighters[0].state = POTREBY_STATE_ACTIVE;
    match.fighters[1].state = POTREBY_STATE_ACTIVE;
    match.fighters[0].current_move = POTREBY_MOVE_LIGHT;
    match.fighters[1].current_move = POTREBY_MOVE_LIGHT;
    for (uint32_t frame = 0U; frame < 1U; ++frame) {
        assert(potreby_match_step(&match) == POTREBY_OK);
    }
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);
    assert(snapshot.fighters[0].health < snapshot.fighters[0].max_health);
    assert(snapshot.fighters[1].health < snapshot.fighters[1].max_health);
}

static void test_round_ends_on_ko_and_best_of_three_advances(void) {
    PotrebyMatch match;
    assert(potreby_match_init(&match, "ivan", "mora", 400U, 99U) == POTREBY_OK);
    match.fighters[1].health = 1U;
    match.fighters[0].x_px = 140;
    match.fighters[1].x_px = 190;
    {
        uint64_t sequence = 1U;
        submit_press(&match, 0U, &sequence, POTREBY_BUTTON_HEAVY);
    }
    for (uint32_t frame = 0U; frame < 30U && match.state == POTREBY_ROUND_FIGHTING; ++frame) {
        (void)potreby_match_step(&match);
    }
    assert(match.state == POTREBY_ROUND_OVER);
    assert(match.result == POTREBY_RESULT_PLAYER_ONE);
    assert(potreby_match_next_round(&match) == POTREBY_OK);
    assert(match.round_index == 2U);
    assert(match.round_wins[0] == 1U);
}

static void test_timer_uses_time_over_and_double_ko_is_draw(void) {
    PotrebyMatch match;
    assert(potreby_match_init(&match, "ivan", "mora", 400U, 1U) == POTREBY_OK);
    for (uint32_t frame = 0U; frame < 60U; ++frame) {
        assert(potreby_match_step(&match) == POTREBY_OK);
    }
    assert(match.state == POTREBY_ROUND_OVER);
    assert(match.result == POTREBY_RESULT_DRAW);

    assert(potreby_match_init(&match, "ivan", "mora", 400U, 1U) == POTREBY_OK);
    match.fighters[0].health = 0U;
    match.fighters[1].health = 0U;
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(match.result == POTREBY_RESULT_DRAW);
}

static void test_render_snapshot_publishes_into_dak_game_engine(void) {
    RenderFixture fixture;
    PotrebyMatch match;
    DakGameRenderItem items[2];
    size_t required = 0U;
    memset(&fixture, 0, sizeof(fixture));
    memset(&fixture.config, 0, sizeof(fixture.config));
    fixture.config.struct_size = (uint32_t)sizeof(fixture.config);
    fixture.config.abi_major = DAK_GAME_ENGINE_ABI_MAJOR;
    fixture.config.abi_minor = DAK_GAME_ENGINE_ABI_MINOR;
    fixture.config.tick_rate_hz = POTREBY_FRAME_RATE_HZ;
    fixture.config.max_substeps_per_advance = 8U;
    fixture.config.max_backlog_ticks = 16U;
    fixture.config.max_frame_delta_ns = DAK_GAME_ENGINE_MAX_FRAME_DELTA_NS;
    fixture.config.world_generation = 99U;
    assert(dak_game_world_init(&fixture.world, &fixture.config,
        fixture.entities, 4U, fixture.inputs, 4U, fixture.events, 8U) == DAK_GAME_OK);
    assert(potreby_match_init(&match, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    assert(dak_game_entity_create(&fixture.world, &fixture.fighters[0]) == DAK_GAME_OK);
    assert(dak_game_entity_create(&fixture.world, &fixture.fighters[1]) == DAK_GAME_OK);
    (void)dak_game_event_pop(&fixture.world, &(DakGameEvent){0});
    (void)dak_game_event_pop(&fixture.world, &(DakGameEvent){0});
    {
        const uint64_t asset_ids[2] = {UINT64_C(1001), UINT64_C(1002)};
        assert(potreby_match_publish_render_snapshot(&match, &fixture.world,
            fixture.fighters, asset_ids) == POTREBY_OK);
    }
    assert(dak_game_world_build_render_snapshot(&fixture.world, items, 2U, &required) == DAK_GAME_OK);
    assert(required == 2U);
    assert(items[0].sprite.asset_id == UINT64_C(1001));
    assert(items[1].sprite.asset_id == UINT64_C(1002));
    assert(items[0].transform.x_q16 < items[1].transform.x_q16);
}

static void test_digest_is_deterministic_for_same_input_stream(void) {
    PotrebyMatch first;
    PotrebyMatch second;
    assert(potreby_match_init(&first, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    assert(potreby_match_init(&second, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    for (uint64_t sequence = 1U; sequence <= 12U; ++sequence) {
        const uint16_t button = sequence == 1U ? POTREBY_BUTTON_LIGHT : 0U;
        assert(potreby_match_submit_input(&first, 0U, sequence, button) == POTREBY_OK);
        assert(potreby_match_submit_input(&second, 0U, sequence, button) == POTREBY_OK);
        assert(potreby_match_step(&first) == POTREBY_OK);
        assert(potreby_match_step(&second) == POTREBY_OK);
    }
    assert(potreby_match_state_digest(&first) == potreby_match_state_digest(&second));
}

int main(void) {
    test_roster_contains_only_ivan_and_mora();
    test_match_uses_fixed_60_hz_and_bounded_round_timer();
    test_invalid_arena_and_duplicate_fighters_are_rejected();
    test_input_sequence_and_sixteen_slot_buffer_are_bounded();
    test_ivan_light_attack_uses_startup_active_recovery_and_hurtbox();
    test_hitstop_freezes_timer_and_hitstun_keeps_full_frame_count();
    test_guard_uses_blockstun_and_nonlethal_chip_damage();
    test_hitbox_miss_does_not_damage_and_input_buffer_expires();
    test_two_active_attacks_can_trade_on_the_same_frame();
    test_round_ends_on_ko_and_best_of_three_advances();
    test_timer_uses_time_over_and_double_ko_is_draw();
    test_render_snapshot_publishes_into_dak_game_engine();
    test_digest_is_deterministic_for_same_input_stream();
    puts("POTREBY_COMBAT_V1:PASS");
    return 0;
}
