#include "dak/game/engine.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct Fixture {
    DakGameWorld world;
    DakGameWorldConfig config;
    DakGameEntitySlot entities[8];
    DakGameInputEvent inputs[8];
    DakGameEvent events[8];
} Fixture;

static DakGameWorldConfig make_config(uint64_t generation, uint32_t tick_rate,
                                      uint32_t max_steps, uint32_t max_backlog,
                                      uint64_t max_frame_delta) {
    DakGameWorldConfig config;
    memset(&config, 0, sizeof(config));
    config.struct_size = (uint32_t)sizeof(config);
    config.abi_major = DAK_GAME_ENGINE_ABI_MAJOR;
    config.abi_minor = DAK_GAME_ENGINE_ABI_MINOR;
    config.tick_rate_hz = tick_rate;
    config.max_substeps_per_advance = max_steps;
    config.max_backlog_ticks = max_backlog;
    config.max_frame_delta_ns = max_frame_delta;
    config.world_generation = generation;
    return config;
}

static void fixture_init_ex(Fixture *fixture, uint32_t event_capacity,
                            uint32_t input_capacity, uint32_t tick_rate,
                            uint32_t max_steps, uint32_t max_backlog,
                            uint64_t max_frame_delta) {
    memset(fixture, 0, sizeof(*fixture));
    fixture->config = make_config(17U, tick_rate, max_steps, max_backlog,
                                  max_frame_delta);
    assert(dak_game_world_init(
        &fixture->world, &fixture->config,
        fixture->entities, 8U,
        fixture->inputs, input_capacity,
        fixture->events, event_capacity
    ) == DAK_GAME_OK);
}

static void fixture_init(Fixture *fixture) {
    fixture_init_ex(fixture, 8U, 8U, 60U, 8U, 16U,
                    DAK_GAME_ENGINE_MAX_FRAME_DELTA_NS);
}

static DakGameEntity create_entity(Fixture *fixture) {
    DakGameEntity entity = {0U, 0U, 0U};
    assert(dak_game_entity_create(&fixture->world, &entity) == DAK_GAME_OK);
    return entity;
}

static DakGameTransform make_transform(int32_t x, int32_t y) {
    DakGameTransform transform;
    transform.x_q16 = x;
    transform.y_q16 = y;
    transform.rotation_turns_q16 = 0;
    transform.scale_x_q16 = DAK_GAME_ENGINE_Q16_ONE;
    transform.scale_y_q16 = DAK_GAME_ENGINE_Q16_ONE;
    return transform;
}

static void test_status_names_are_stable(void) {
    assert(strcmp(dak_game_status_name(DAK_GAME_OK), "ok") == 0);
    assert(strcmp(dak_game_status_name(DAK_GAME_QUEUE_FULL), "bounded queue is full") == 0);
    assert(strcmp(dak_game_status_name(DAK_GAME_BACKPRESSURE),
                  "simulation backlog requires backpressure") == 0);
    assert(strcmp(dak_game_status_name((DakGameStatus)999),
                  "unknown game status") == 0);
}

static void test_world_init_rejects_invalid_configuration(void) {
    Fixture fixture;
    memset(&fixture, 0, sizeof(fixture));
    fixture.config = make_config(1U, 0U, 1U, 1U, 1000000U);
    assert(dak_game_world_init(
        &fixture.world, &fixture.config,
        fixture.entities, 8U, fixture.inputs, 8U, fixture.events, 8U
    ) == DAK_GAME_INVALID_ARGUMENT);

    fixture.config = make_config(1U, 60U, 2U, 1U, 1000000U);
    assert(dak_game_world_init(
        &fixture.world, &fixture.config,
        fixture.entities, 8U, fixture.inputs, 8U, fixture.events, 8U
    ) == DAK_GAME_INVALID_ARGUMENT);

    fixture.config = make_config(1U, 60U, 1U, 1U, 1000000U);
    fixture.config.abi_major = 99U;
    assert(dak_game_world_init(
        &fixture.world, &fixture.config,
        fixture.entities, 8U, fixture.inputs, 8U, fixture.events, 8U
    ) == DAK_GAME_ABI_MISMATCH);
}

static void test_entity_generations_and_stale_handles(void) {
    Fixture fixture;
    DakGameEntity first;
    DakGameEntity second;
    DakGameTransform transform = make_transform(1, 2);
    DakGameTransform output = {0};
    DakGameEvent event = {0};
    fixture_init(&fixture);

    first = create_entity(&fixture);
    assert(dak_game_event_pop(&fixture.world, &event) == DAK_GAME_OK);
    assert(event.kind == DAK_GAME_EVENT_ENTITY_CREATED);
    assert(event.entity.index == first.index);
    assert(event.entity.generation == first.generation);

    assert(dak_game_entity_set_transform(&fixture.world, first, &transform) == DAK_GAME_OK);
    assert(dak_game_entity_get_transform(&fixture.world, first, &output) == DAK_GAME_OK);
    assert(output.x_q16 == 1 && output.y_q16 == 2);
    assert(dak_game_entity_destroy(&fixture.world, first) == DAK_GAME_OK);
    assert(dak_game_event_pop(&fixture.world, &event) == DAK_GAME_OK);
    assert(event.kind == DAK_GAME_EVENT_ENTITY_DESTROYED);

    assert(dak_game_entity_get_transform(&fixture.world, first, &output) ==
           DAK_GAME_STALE_HANDLE);
    assert(dak_game_entity_destroy(&fixture.world, first) == DAK_GAME_STALE_HANDLE);

    second = create_entity(&fixture);
    assert(second.index == first.index);
    assert(second.generation == first.generation + 1U);
    assert(second.world_generation == first.world_generation);
    assert(dak_game_entity_set_transform(&fixture.world, first, &transform) ==
           DAK_GAME_STALE_HANDLE);
    assert(dak_game_world_shutdown(&fixture.world) == DAK_GAME_OK);
    assert(dak_game_world_advance(&fixture.world, 0U, &(DakGameAdvanceReport){0}) ==
           DAK_GAME_NOT_INITIALIZED);
}

static void test_event_queue_full_does_not_create_partial_entity(void) {
    Fixture fixture;
    DakGameEntity first;
    DakGameEntity second = {0U, 0U, 0U};
    DakGameEvent event = {0};
    fixture_init_ex(&fixture, 1U, 8U, 60U, 4U, 8U,
                    DAK_GAME_ENGINE_MAX_FRAME_DELTA_NS);

    first = create_entity(&fixture);
    assert(dak_game_entity_create(&fixture.world, &second) == DAK_GAME_QUEUE_FULL);
    assert(dak_game_event_pop(&fixture.world, &event) == DAK_GAME_OK);
    assert(event.entity.index == first.index);
    second = create_entity(&fixture);
    assert(second.index == first.index + 1U);
}

static void test_fixed_step_integer_motion_has_no_sixty_tick_drift(void) {
    Fixture fixture;
    DakGameEntity entity;
    DakGameTransform transform = make_transform(0, 0);
    DakGameTransform output = {0};
    DakGameVelocity velocity = {DAK_GAME_ENGINE_Q16_ONE, -2 * DAK_GAME_ENGINE_Q16_ONE};
    uint64_t completed_steps = 0U;
    DakGameAdvanceReport report = {0};
    fixture_init(&fixture);

    entity = create_entity(&fixture);
    assert(dak_game_event_pop(&fixture.world, &(DakGameEvent){0}) == DAK_GAME_OK);
    assert(dak_game_entity_set_transform(&fixture.world, entity, &transform) == DAK_GAME_OK);
    assert(dak_game_entity_set_velocity(&fixture.world, entity, &velocity) == DAK_GAME_OK);

    for (uint32_t frame = 0U; frame < 60U; ++frame) {
        assert(dak_game_world_advance(&fixture.world, UINT64_C(16666667), &report) ==
               DAK_GAME_OK);
        completed_steps += report.steps_completed;
    }
    assert(completed_steps == 60U);
    assert(report.tick_index == 60U);
    assert(dak_game_entity_get_transform(&fixture.world, entity, &output) == DAK_GAME_OK);
    assert(output.x_q16 == DAK_GAME_ENGINE_Q16_ONE);
    assert(output.y_q16 == -2 * DAK_GAME_ENGINE_Q16_ONE);
}

static void test_tick_overflow_is_atomic(void) {
    Fixture fixture;
    DakGameEntity entity;
    DakGameTransform transform = make_transform(INT32_MAX, 0);
    DakGameTransform output = {0};
    DakGameVelocity velocity = {DAK_GAME_ENGINE_Q16_ONE, 0};
    DakGameAdvanceReport report = {0};
    fixture_init(&fixture);

    entity = create_entity(&fixture);
    (void)dak_game_event_pop(&fixture.world, &(DakGameEvent){0});
    assert(dak_game_entity_set_transform(&fixture.world, entity, &transform) == DAK_GAME_OK);
    assert(dak_game_entity_set_velocity(&fixture.world, entity, &velocity) == DAK_GAME_OK);

    assert(dak_game_world_advance(&fixture.world, UINT64_C(16666667), &report) ==
           DAK_GAME_NUMERIC_OVERFLOW);
    assert(report.tick_index == 0U);
    assert(report.steps_completed == 0U);
    assert(dak_game_entity_get_transform(&fixture.world, entity, &output) == DAK_GAME_OK);
    assert(output.x_q16 == INT32_MAX);

    velocity.x_units_per_second_q16 = 0;
    assert(dak_game_entity_set_velocity(&fixture.world, entity, &velocity) == DAK_GAME_OK);
    assert(dak_game_world_advance(&fixture.world, 0U, &report) == DAK_GAME_OK);
    assert(report.tick_index == 1U);
}

static void test_backpressure_preserves_bounded_backlog(void) {
    Fixture fixture;
    DakGameAdvanceReport report = {0};
    fixture_init_ex(&fixture, 8U, 8U, 60U, 2U, 4U,
                    DAK_GAME_ENGINE_MAX_FRAME_DELTA_NS);

    assert(dak_game_world_advance(&fixture.world, UINT64_C(60000000), &report) ==
           DAK_GAME_BACKPRESSURE);
    assert(report.steps_completed == 2U);
    assert(report.tick_index == 2U);
    assert(report.backlog_ticks == 1U);
    assert(dak_game_world_advance(&fixture.world, 0U, &report) == DAK_GAME_OK);
    assert(report.steps_completed == 1U);
    assert(report.tick_index == 3U);
    assert(report.backlog_ticks == 0U);

    assert(dak_game_world_advance(&fixture.world, UINT64_C(100000000), &report) ==
           DAK_GAME_BACKPRESSURE);
    assert(report.tick_index == 3U);
    assert(report.steps_completed == 0U);
}

static void test_clock_jump_is_rejected_without_advancing(void) {
    Fixture fixture;
    DakGameAdvanceReport report = {0};
    fixture_init_ex(&fixture, 8U, 8U, 60U, 4U, 8U, UINT64_C(10000000));

    assert(dak_game_world_advance(&fixture.world, UINT64_C(10000001), &report) ==
           DAK_GAME_CLOCK_JUMP);
    assert(report.tick_index == 0U);
    assert(report.accumulator_units == 0U);
}

static DakGameInputEvent make_input(uint64_t sequence, uint64_t timestamp) {
    DakGameInputEvent event;
    memset(&event, 0, sizeof(event));
    event.struct_size = (uint32_t)sizeof(event);
    event.abi_major = DAK_GAME_ENGINE_ABI_MAJOR;
    event.abi_minor = DAK_GAME_ENGINE_ABI_MINOR;
    event.kind = (uint32_t)DAK_GAME_INPUT_BUTTON;
    event.sequence = sequence;
    event.captured_monotonic_ns = timestamp;
    event.device_id = 77U;
    event.code = 1U;
    event.value_x = 1;
    return event;
}

static void test_input_queue_is_bounded_and_monotonic(void) {
    Fixture fixture;
    DakGameInputEvent input = {0};
    DakGameInputEvent output = {0};
    fixture_init_ex(&fixture, 8U, 1U, 60U, 4U, 8U,
                    DAK_GAME_ENGINE_MAX_FRAME_DELTA_NS);

    input = make_input(1U, 100U);
    assert(dak_game_input_push(&fixture.world, &input) == DAK_GAME_OK);
    assert(dak_game_input_push(&fixture.world, &input) == DAK_GAME_QUEUE_FULL);
    assert(dak_game_input_pop(&fixture.world, &output) == DAK_GAME_OK);
    assert(output.sequence == 1U);
    assert(dak_game_input_pop(&fixture.world, &output) == DAK_GAME_QUEUE_EMPTY);

    input = make_input(1U, 101U);
    assert(dak_game_input_push(&fixture.world, &input) == DAK_GAME_STALE_SEQUENCE);
    input = make_input(2U, 99U);
    /* Sequence is newer, but the capture timestamp regressed: reject as stale input. */
    assert(dak_game_input_push(&fixture.world, &input) == DAK_GAME_STALE_SEQUENCE);
    input = make_input(2U, 101U);
    assert(dak_game_input_push(&fixture.world, &input) == DAK_GAME_OK);
}

static void test_audio_intent_and_render_snapshot(void) {
    Fixture fixture;
    DakGameEntity entity;
    DakGameTransform transform = make_transform(10, 20);
    DakGameSprite sprite = {42U, UINT32_C(0xFFFFFFFF), 3};
    DakGameRenderItem items[1];
    DakGameEvent event = {0};
    size_t required = 0U;
    fixture_init(&fixture);

    entity = create_entity(&fixture);
    (void)dak_game_event_pop(&fixture.world, &event);
    assert(dak_game_entity_set_transform(&fixture.world, entity, &transform) == DAK_GAME_OK);
    assert(dak_game_entity_set_sprite(&fixture.world, entity, &sprite) == DAK_GAME_OK);

    items[0].entity.index = UINT32_C(999);
    assert(dak_game_world_build_render_snapshot(&fixture.world, items, 0U, &required) ==
           DAK_GAME_BUFFER_TOO_SMALL);
    assert(required == 1U);
    assert(items[0].entity.index == UINT32_C(999));
    assert(dak_game_world_build_render_snapshot(&fixture.world, items, 1U, &required) ==
           DAK_GAME_OK);
    assert(required == 1U);
    assert(items[0].entity.index == entity.index);
    assert(items[0].sprite.asset_id == 42U);
    assert(items[0].transform.x_q16 == 10);

    assert(dak_game_audio_emit(&fixture.world, entity, 99U, 900U, -250, 1U) ==
           DAK_GAME_OK);
    assert(dak_game_event_pop(&fixture.world, &event) == DAK_GAME_OK);
    assert(event.kind == DAK_GAME_EVENT_AUDIO_CUE);
    assert(event.asset_id == 99U);
    assert(event.volume_permille == 900U);
    assert(event.pan_permille == -250);
    assert(event.loop == 1U);
    assert(dak_game_audio_emit(&fixture.world, entity, 99U, 1001U, 0, 0U) ==
           DAK_GAME_INVALID_ARGUMENT);
}

static void test_state_digest_is_deterministic_and_changes_with_state(void) {
    Fixture left;
    Fixture right;
    DakGameEntity left_entity;
    DakGameEntity right_entity;
    DakGameTransform transform = make_transform(5, -7);
    uint64_t left_digest = 0U;
    uint64_t right_digest = 0U;
    fixture_init(&left);
    fixture_init(&right);

    left_entity = create_entity(&left);
    right_entity = create_entity(&right);
    assert(dak_game_entity_set_transform(&left.world, left_entity, &transform) == DAK_GAME_OK);
    assert(dak_game_entity_set_transform(&right.world, right_entity, &transform) == DAK_GAME_OK);
    assert(dak_game_world_state_digest(&left.world, &left_digest) == DAK_GAME_OK);
    assert(dak_game_world_state_digest(&right.world, &right_digest) == DAK_GAME_OK);
    assert(left_digest == right_digest);

    transform.x_q16 += 1;
    assert(dak_game_entity_set_transform(&right.world, right_entity, &transform) == DAK_GAME_OK);
    assert(dak_game_world_state_digest(&right.world, &right_digest) == DAK_GAME_OK);
    assert(left_digest != right_digest);
}

static void test_shutdown_releases_world_state_only(void) {
    Fixture fixture;
    DakGameEntity entity;
    fixture_init(&fixture);
    entity = create_entity(&fixture);
    assert(entity.generation != 0U);
    assert(dak_game_world_shutdown(&fixture.world) == DAK_GAME_OK);
    assert(fixture.world.initialized == 0U);
    assert(fixture.entities[0].active == 1U);
    assert(dak_game_world_shutdown(&fixture.world) == DAK_GAME_NOT_INITIALIZED);
}

int main(void) {
    test_status_names_are_stable();
    test_world_init_rejects_invalid_configuration();
    test_entity_generations_and_stale_handles();
    test_event_queue_full_does_not_create_partial_entity();
    test_fixed_step_integer_motion_has_no_sixty_tick_drift();
    test_tick_overflow_is_atomic();
    test_backpressure_preserves_bounded_backlog();
    test_clock_jump_is_rejected_without_advancing();
    test_input_queue_is_bounded_and_monotonic();
    test_audio_intent_and_render_snapshot();
    test_state_digest_is_deterministic_and_changes_with_state();
    test_shutdown_releases_world_state_only();
    puts("DAK_GAME_ENGINE_V1:PASS");
    return 0;
}
