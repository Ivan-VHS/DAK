#include "potreby/combat.h"
#include "potreby/replay.h"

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

static void test_roster_contains_exactly_fifteen_fighters(void) {
    static const char *const expected_ids[POTREBY_ROSTER_COUNT] = {
        "ivan",
        "mora",
        "kurt",
        "vita",
        "r01",
        "blop",
        "shadow",
        "skech",
        "vera",
        "leya",
        "marta",
        "nika",
        "boris",
        "max",
        "shcherbaty"
    };
    assert(potreby_fighter_count() == POTREBY_ROSTER_COUNT);
    for (size_t index = 0U; index < POTREBY_ROSTER_COUNT; ++index) {
        const PotrebyFighterDefinition *fighter = potreby_fighter_at(index);
        assert(fighter != NULL);
        assert(strcmp(fighter->id, expected_ids[index]) == 0);
        assert(potreby_fighter_find(expected_ids[index]) == fighter);
        assert(potreby_fighter_definition_validate(fighter) == POTREBY_OK);
    }
    assert(potreby_fighter_at(POTREBY_ROSTER_COUNT) == NULL);
    assert(potreby_fighter_find("kairo") == NULL);
    assert(potreby_fighter_find("suri") == NULL);
    assert(potreby_fighter_find("raze") == NULL);
    assert(potreby_fighter_find("unknown") == NULL);
}

static void test_every_roster_entry_can_start_a_match(void) {
    PotrebyMatch match;
    for (size_t index = 0U; index < POTREBY_ROSTER_COUNT; ++index) {
        const PotrebyFighterDefinition *first = potreby_fighter_at(index);
        const PotrebyFighterDefinition *second = potreby_fighter_at((index + 1U) % POTREBY_ROSTER_COUNT);
        assert(first != NULL && second != NULL);
        assert(potreby_match_init(&match, first->id, second->id, 960U, 99U) == POTREBY_OK);
        assert(match.fighters[0].definition == first);
        assert(match.fighters[1].definition == second);
    }
}
static void test_match_uses_fixed_60_hz_and_bounded_round_timer(void) {
    assert(POTREBY_ABI_MAJOR == 1U);
    assert(POTREBY_ABI_MINOR == 2U);
    assert(POTREBY_REPLAY_VERSION == 2U);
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

static void test_input_sequence_and_eight_slot_buffer_are_bounded(void) {
    PotrebyMatch match;
    assert(potreby_match_init(&match, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    assert(potreby_match_submit_input(&match, 0U, 1U, POTREBY_BUTTON_LIGHT) == POTREBY_OK);
    assert(potreby_match_submit_input(&match, 0U, 1U, 0U) == POTREBY_STALE_SEQUENCE);
    assert(potreby_match_submit_input(&match, 0U, 2U, 0U) == POTREBY_OK);
    for (uint64_t attack_index = 0U; attack_index < 7U; ++attack_index) {
        const uint64_t attack_sequence = 3U + attack_index * 2U;
        assert(potreby_match_submit_input(&match, 0U, attack_sequence, POTREBY_BUTTON_HEAVY) == POTREBY_OK);
        assert(potreby_match_submit_input(&match, 0U, attack_sequence + 1U, 0U) == POTREBY_OK);
    }
    assert(POTREBY_INPUT_BUFFER_CAPACITY == 8U);
    assert(POTREBY_INPUT_BUFFER_WINDOW_FRAMES == 8U);
    assert(potreby_match_submit_input(&match, 0U, 17U, POTREBY_BUTTON_SPECIAL) == POTREBY_INPUT_BUFFER_FULL);
}

static void submit_press(PotrebyMatch *match, uint8_t player, uint64_t *sequence, uint16_t button) {
    assert(potreby_match_submit_input(match, player, (*sequence)++, button) == POTREBY_OK);
    assert(potreby_match_submit_input(match, player, (*sequence)++, 0U) == POTREBY_OK);
}

static void test_input_queued_during_hitstop_survives_the_freeze(void) {
    PotrebyMatch match;
    uint64_t sequence = 1U;
    assert(potreby_match_init(&match, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    match.hitstop_remaining = 3U;
    const uint64_t frame_before_hitstop = match.frame_index;
    submit_press(&match, 0U, &sequence, POTREBY_BUTTON_LIGHT);
    assert(match.fighters[0].input_count == 1U);

    for (uint32_t frame = 0U; frame < 3U; ++frame) {
        assert(potreby_match_step(&match) == POTREBY_OK);
        assert(match.frame_index == frame_before_hitstop);
        assert(match.fighters[0].input_count == 1U);
        assert(match.fighters[0].state == POTREBY_STATE_IDLE);
    }

    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(match.frame_index == frame_before_hitstop + 1U);
    assert(match.fighters[0].input_count == 0U);
    assert(match.fighters[0].state == POTREBY_STATE_STARTUP);
}

static void test_frame_data_limits_match_reaper_policy(void) {
    const PotrebyFighterDefinition *original = potreby_fighter_find("ivan");
    PotrebyFighterDefinition candidate;
    assert(original != NULL);
    assert(POTREBY_MAX_STARTUP_FRAMES == 120U);
    assert(POTREBY_MAX_ACTIVE_FRAMES == 60U);
    assert(POTREBY_MAX_RECOVERY_FRAMES == 180U);

    candidate = *original;
    candidate.moves[POTREBY_MOVE_LIGHT].startup_frames =
        (uint16_t)(POTREBY_MAX_STARTUP_FRAMES + 1U);
    assert(potreby_fighter_definition_validate(&candidate) == POTREBY_INVALID_DEFINITION);

    candidate = *original;
    candidate.moves[POTREBY_MOVE_LIGHT].active_frames =
        (uint16_t)(POTREBY_MAX_ACTIVE_FRAMES + 1U);
    assert(potreby_fighter_definition_validate(&candidate) == POTREBY_INVALID_DEFINITION);

    candidate = *original;
    candidate.moves[POTREBY_MOVE_LIGHT].recovery_frames =
        (uint16_t)(POTREBY_MAX_RECOVERY_FRAMES + 1U);
    assert(potreby_fighter_definition_validate(&candidate) == POTREBY_INVALID_DEFINITION);
}

static void test_zero_recovery_is_valid_and_skips_recovery_state(void) {
    const PotrebyFighterDefinition *original = potreby_fighter_find("ivan");
    PotrebyFighterDefinition zero_recovery;
    PotrebyMatch match;
    assert(original != NULL);
    zero_recovery = *original;
    zero_recovery.moves[POTREBY_MOVE_LIGHT].recovery_frames = 0U;
    assert(potreby_fighter_definition_validate(&zero_recovery) == POTREBY_OK);

    assert(potreby_match_init(&match, "ivan", "mora", 960U, 99U) == POTREBY_OK);
    match.fighters[0].definition = &zero_recovery;
    match.fighters[0].x_px = 100;
    match.fighters[1].x_px = 820;
    match.fighters[0].state = POTREBY_STATE_ACTIVE;
    match.fighters[0].current_move = POTREBY_MOVE_LIGHT;
    match.fighters[0].state_frames =
        (uint16_t)(zero_recovery.moves[POTREBY_MOVE_LIGHT].active_frames - 1U);
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(match.fighters[0].state == POTREBY_STATE_IDLE);
    assert(match.fighters[0].state_frames == 0U);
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
    assert(snapshot.fighters[0].current_move == POTREBY_MOVE_LIGHT);
    assert(snapshot.fighters[0].is_guarding == 0U);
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
        const uint64_t simulation_frame_before_hitstop = match.frame_index;
        const uint64_t host_step_before_hitstop = match.step_index;
        for (uint32_t frame = 0U; frame < 3U; ++frame) {
            assert(potreby_match_step(&match) == POTREBY_OK);
        }
        assert(match.timer_frames == timer_before_hitstop);
        assert(match.frame_index == simulation_frame_before_hitstop);
        assert(match.step_index == host_step_before_hitstop + 3U);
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
    assert(snapshot.fighters[1].is_guarding == 1U);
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

static void test_seeded_rng_and_render_interpolation(void) {
    PotrebyMatch first;
    PotrebyMatch second;
    PotrebyMatchSnapshot snapshot;
    int32_t x0;
    int32_t x1;
    assert(potreby_match_init_seeded(&first, "ivan", "mora", 960U, 99U, UINT64_C(12345)) == POTREBY_OK);
    assert(potreby_match_init_seeded(&second, "ivan", "mora", 960U, 99U, UINT64_C(12345)) == POTREBY_OK);
    for (uint32_t i = 0U; i < 64U; ++i) {
        assert(potreby_match_random_u32(&first) == potreby_match_random_u32(&second));
    }
    assert(potreby_match_state_digest(&first) == potreby_match_state_digest(&second));
    assert(potreby_match_submit_input(&first, 0U, 1U, POTREBY_BUTTON_RIGHT) == POTREBY_OK);
    assert(potreby_match_step(&first) == POTREBY_OK);
    assert(potreby_match_snapshot(&first, &snapshot) == POTREBY_OK);
    assert(potreby_match_interpolated_x_q16(&snapshot, 0U, 0U, &x0) == POTREBY_OK);
    assert(potreby_match_interpolated_x_q16(&snapshot, 0U, POTREBY_INTERPOLATION_ONE, &x1) == POTREBY_OK);
    assert(x0 == snapshot.fighters[0].previous_x_px * DAK_GAME_ENGINE_Q16_ONE);
    assert(x1 == snapshot.fighters[0].x_px * DAK_GAME_ENGINE_Q16_ONE);
}

static void test_jump_arc_and_vertical_interpolation(void) {
    PotrebyMatch match;
    PotrebyMatchSnapshot snapshot;
    int32_t previous_q16 = 0;
    int32_t current_q16 = 0;

    assert(potreby_match_init_seeded(
        &match, "ivan", "mora", 960U, 99U, UINT64_C(77)) == POTREBY_OK);
    assert(potreby_match_submit_input(
        &match, 0U, 1U, (uint16_t)POTREBY_BUTTON_JUMP) == POTREBY_OK);
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);
    assert(snapshot.fighters[0].y_px > 0);
    assert(snapshot.fighters[0].grounded == 0U);
    assert(potreby_match_interpolated_y_q16(
        &snapshot, 0U, 0U, &previous_q16) == POTREBY_OK);
    assert(potreby_match_interpolated_y_q16(
        &snapshot, 0U, POTREBY_INTERPOLATION_ONE, &current_q16) == POTREBY_OK);
    assert(previous_q16 ==
        snapshot.fighters[0].previous_y_px * DAK_GAME_ENGINE_Q16_ONE);
    assert(current_q16 ==
        snapshot.fighters[0].y_px * DAK_GAME_ENGINE_Q16_ONE);

    for (uint64_t sequence = 2U; sequence <= 28U; ++sequence) {
        assert(potreby_match_submit_input(&match, 0U, sequence, 0U) == POTREBY_OK);
        assert(potreby_match_step(&match) == POTREBY_OK);
    }
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);
    assert(snapshot.fighters[0].y_px == 0);
    assert(snapshot.fighters[0].grounded == 1U);
}

static void test_replay_round_trip_and_digest_verification(void) {
    PotrebyMatch live;
    PotrebyMatch playback_match;
    PotrebyReplay replay;
    PotrebyReplay decoded;
    PotrebyReplayPlayback playback;
    PotrebyReplayEvent events[160];
    PotrebyReplayEvent decoded_events[160];
    uint8_t bytes[POTREBY_REPLAY_HEADER_BYTES + 160U * POTREBY_REPLAY_EVENT_BYTES + POTREBY_REPLAY_TRAILER_BYTES];
    size_t written = 0U;
    uint64_t sequence[POTREBY_FIGHTER_COUNT] = {0U, 0U};
    assert(potreby_match_init_seeded(&live, "kurt", "shcherbaty", 960U, 99U, UINT64_C(0xC0FFEE)) == POTREBY_OK);
    assert(potreby_replay_init(&replay, events, 160U, &live) == POTREBY_REPLAY_OK);
    for (uint32_t frame = 0U; frame < 20U; ++frame) {
        const uint16_t p1 = frame == 1U ? (uint16_t)POTREBY_BUTTON_LIGHT :
            (frame == 5U ? (uint16_t)POTREBY_BUTTON_JUMP : 0U);
        const uint16_t p2 = frame >= 8U && frame < 12U ? (uint16_t)POTREBY_BUTTON_GUARD : 0U;
        ++sequence[0];
        ++sequence[1];
        assert(potreby_match_submit_input(&live, 0U, sequence[0], p1) == POTREBY_OK);
        assert(potreby_replay_record_input(&replay, 0U, sequence[0], p1) == POTREBY_REPLAY_OK);
        assert(potreby_match_submit_input(&live, 1U, sequence[1], p2) == POTREBY_OK);
        assert(potreby_replay_record_input(&replay, 1U, sequence[1], p2) == POTREBY_REPLAY_OK);
        assert(potreby_match_step(&live) == POTREBY_OK);
        assert(potreby_replay_record_step(&replay, &live) == POTREBY_REPLAY_OK);
    }
    assert(potreby_replay_encode(&replay, bytes, sizeof(bytes), &written) == POTREBY_REPLAY_OK);
    assert(written == potreby_replay_encoded_size(&replay));
    assert(potreby_replay_decode(bytes, written, &decoded, decoded_events, 160U) == POTREBY_REPLAY_OK);
    assert(potreby_replay_playback_start(&decoded, &playback_match, &playback) == POTREBY_REPLAY_OK);
    for (;;) {
        const PotrebyReplayStatus status = potreby_replay_playback_step(&decoded, &playback, &playback_match);
        if (status == POTREBY_REPLAY_COMPLETE) break;
        assert(status == POTREBY_REPLAY_OK);
    }
    assert(potreby_match_state_digest(&live) == potreby_match_state_digest(&playback_match));
    bytes[8U] = UINT8_C(1);
    bytes[9U] = UINT8_C(0);
    assert(potreby_replay_decode(bytes, written, &decoded, decoded_events, 160U) ==
        POTREBY_REPLAY_UNSUPPORTED_VERSION);
    bytes[8U] = UINT8_C(2);
    bytes[9U] = UINT8_C(0);
    bytes[written - 1U] ^= UINT8_C(0x01);
    assert(potreby_replay_decode(bytes, written, &decoded, decoded_events, 160U) == POTREBY_REPLAY_CORRUPT);
}

static void test_replay_supports_every_selectable_fighter(void) {
    const size_t roster_count = potreby_fighter_roster_count();
    assert(roster_count == POTREBY_ROSTER_COUNT);

    for (size_t index = 0U; index < roster_count; ++index) {
        const PotrebyFighterDefinition *first = potreby_fighter_at(index);
        const PotrebyFighterDefinition *second =
            potreby_fighter_at((index + 1U) % roster_count);
        PotrebyMatch initial_match;
        PotrebyMatch playback_match;
        PotrebyReplay replay;
        PotrebyReplay decoded;
        PotrebyReplayPlayback playback;
        PotrebyReplayEvent events[1];
        PotrebyReplayEvent decoded_events[1];
        uint8_t encoded[POTREBY_REPLAY_HEADER_BYTES + POTREBY_REPLAY_TRAILER_BYTES];
        size_t written = 0U;

        assert(first != NULL);
        assert(second != NULL);
        assert(first != second);
        assert(potreby_match_init_seeded(
            &initial_match, first->id, second->id, 960U, 99U,
            (uint64_t)index + UINT64_C(1)) == POTREBY_OK);
        assert(potreby_replay_init(&replay, events, 1U, &initial_match) == POTREBY_REPLAY_OK);
        assert(potreby_replay_encode(&replay, encoded, sizeof(encoded), &written) ==
               POTREBY_REPLAY_OK);
        assert(written == sizeof(encoded));
        assert(potreby_replay_decode(
            encoded, written, &decoded, decoded_events, 1U) == POTREBY_REPLAY_OK);
        assert(potreby_replay_playback_start(&decoded, &playback_match, &playback) ==
               POTREBY_REPLAY_OK);
        assert(strcmp(playback_match.fighters[0].definition->id, first->id) == 0);
        assert(strcmp(playback_match.fighters[1].definition->id, second->id) == 0);
    }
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

static void test_twenty_seeded_replay_scenarios_round_trip(void) {
    PotrebyReplayEvent events[512];
    PotrebyReplayEvent decoded_events[512];
    uint8_t encoded[POTREBY_REPLAY_HEADER_BYTES + 512U * POTREBY_REPLAY_EVENT_BYTES +
        POTREBY_REPLAY_TRAILER_BYTES];

    for (uint32_t scenario = 0U; scenario < 20U; ++scenario) {
        const PotrebyFighterDefinition *player_one = potreby_fighter_at(scenario % POTREBY_ROSTER_COUNT);
        const PotrebyFighterDefinition *player_two =
            potreby_fighter_at((scenario + 1U) % POTREBY_ROSTER_COUNT);
        PotrebyMatch live;
        PotrebyMatch replayed;
        PotrebyReplay replay;
        PotrebyReplay decoded;
        PotrebyReplayPlayback playback;
        uint64_t sequence[POTREBY_FIGHTER_COUNT] = {0U, 0U};
        size_t encoded_bytes = 0U;

        assert(player_one != NULL && player_two != NULL);
        assert(potreby_match_init_seeded(&live, player_one->id, player_two->id, 960U, 10U,
            UINT64_C(0xC0FFEE) + scenario) == POTREBY_OK);
        assert(potreby_replay_init(&replay, events, 512U, &live) == POTREBY_REPLAY_OK);

        for (uint32_t frame = 0U; frame < 140U; ++frame) {
            const uint16_t player_one_buttons = frame < 70U ? (uint16_t)POTREBY_BUTTON_RIGHT :
                (frame == 72U ? (uint16_t)POTREBY_BUTTON_LIGHT :
                (frame == 95U ? (uint16_t)POTREBY_BUTTON_HEAVY : 0U));
            const uint16_t player_two_buttons = frame < 70U ? (uint16_t)POTREBY_BUTTON_LEFT :
                (frame >= 75U && frame < 90U ? (uint16_t)POTREBY_BUTTON_GUARD :
                (frame == 100U ? (uint16_t)POTREBY_BUTTON_HEAVY : 0U));

            ++sequence[0];
            assert(potreby_match_submit_input(&live, 0U, sequence[0], player_one_buttons) == POTREBY_OK);
            assert(potreby_replay_record_input(&replay, 0U, sequence[0], player_one_buttons) == POTREBY_REPLAY_OK);
            ++sequence[1];
            assert(potreby_match_submit_input(&live, 1U, sequence[1], player_two_buttons) == POTREBY_OK);
            assert(potreby_replay_record_input(&replay, 1U, sequence[1], player_two_buttons) == POTREBY_REPLAY_OK);
            assert(potreby_match_step(&live) == POTREBY_OK);
            assert(potreby_replay_record_step(&replay, &live) == POTREBY_REPLAY_OK);
        }

        assert(replay.event_count == 420U);
        assert(potreby_replay_encode(&replay, encoded, sizeof(encoded), &encoded_bytes) == POTREBY_REPLAY_OK);
        assert(potreby_replay_decode(encoded, encoded_bytes, &decoded, decoded_events, 512U) == POTREBY_REPLAY_OK);
        assert(potreby_replay_playback_start(&decoded, &replayed, &playback) == POTREBY_REPLAY_OK);
        for (;;) {
            const PotrebyReplayStatus status =
                potreby_replay_playback_step(&decoded, &playback, &replayed);
            if (status == POTREBY_REPLAY_COMPLETE) break;
            assert(status == POTREBY_REPLAY_OK);
        }
        assert(potreby_match_state_digest(&live) == potreby_match_state_digest(&replayed));
    }
}

static void test_one_thousand_headless_bot_rounds(void) {
    uint64_t total_steps = 0U;
    uint64_t final_digest = 0U;

    for (uint32_t round = 0U; round < 1000U; ++round) {
        const PotrebyFighterDefinition *player_one =
            potreby_fighter_at(round % POTREBY_ROSTER_COUNT);
        const PotrebyFighterDefinition *player_two =
            potreby_fighter_at((round + 1U) % POTREBY_ROSTER_COUNT);
        PotrebyMatch match;
        uint64_t sequence[POTREBY_FIGHTER_COUNT] = {1U, 1U};
        assert(player_one != NULL && player_two != NULL);
        assert(potreby_match_init_seeded(&match, player_one->id, player_two->id,
            960U, 4U, UINT64_C(0x504F545245425931) + round) == POTREBY_OK);

        for (uint32_t frame = 0U;
             frame < 4U * POTREBY_FRAME_RATE_HZ && match.state == POTREBY_ROUND_FIGHTING;
             ++frame) {
            const uint16_t player_one_buttons = (uint16_t)(POTREBY_BUTTON_RIGHT |
                ((frame % 11U) == 0U ? POTREBY_BUTTON_LIGHT : 0U));
            const uint16_t player_two_buttons = (uint16_t)(POTREBY_BUTTON_LEFT |
                ((frame % 13U) == 0U ? POTREBY_BUTTON_HEAVY : 0U));
            assert(potreby_match_submit_input(&match, 0U, sequence[0]++,
                player_one_buttons) == POTREBY_OK);
            assert(potreby_match_submit_input(&match, 1U, sequence[1]++,
                player_two_buttons) == POTREBY_OK);
            assert(potreby_match_step(&match) == POTREBY_OK);
        }

        assert(match.state == POTREBY_ROUND_OVER);
        assert(match.result != POTREBY_RESULT_NONE);
        assert(match.step_index > 0U);
        total_steps += match.step_index;
        final_digest = potreby_match_state_digest(&match);
        assert(final_digest != 0U);
    }

    assert(total_steps >= UINT64_C(1000));
    assert(final_digest != 0U);
}

int main(void) {
    test_roster_contains_exactly_fifteen_fighters();
    test_every_roster_entry_can_start_a_match();
    test_match_uses_fixed_60_hz_and_bounded_round_timer();
    test_invalid_arena_and_duplicate_fighters_are_rejected();
    test_input_sequence_and_eight_slot_buffer_are_bounded();
    test_input_queued_during_hitstop_survives_the_freeze();
    test_frame_data_limits_match_reaper_policy();
    test_zero_recovery_is_valid_and_skips_recovery_state();
    test_ivan_light_attack_uses_startup_active_recovery_and_hurtbox();
    test_hitstop_freezes_timer_and_hitstun_keeps_full_frame_count();
    test_guard_uses_blockstun_and_nonlethal_chip_damage();
    test_hitbox_miss_does_not_damage_and_input_buffer_expires();
    test_two_active_attacks_can_trade_on_the_same_frame();
    test_round_ends_on_ko_and_best_of_three_advances();
    test_timer_uses_time_over_and_double_ko_is_draw();
    test_render_snapshot_publishes_into_dak_game_engine();
    test_digest_is_deterministic_for_same_input_stream();
    test_seeded_rng_and_render_interpolation();
    test_jump_arc_and_vertical_interpolation();
    test_replay_round_trip_and_digest_verification();
    test_twenty_seeded_replay_scenarios_round_trip();
    test_one_thousand_headless_bot_rounds();
    puts("POTREBY_COMBAT_V2:PASS");
    return 0;
}
