#ifndef DAK_GAME_ENGINE_H
#define DAK_GAME_ENGINE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_ENGINE_ABI_MAJOR 1U
#define DAK_GAME_ENGINE_ABI_MINOR 0U
#define DAK_GAME_ENGINE_Q16_ONE INT32_C(65536)
#define DAK_GAME_ENGINE_MAX_TICK_HZ 1000U
#define DAK_GAME_ENGINE_MAX_FRAME_DELTA_NS UINT64_C(250000000)
#define DAK_GAME_ENGINE_MAX_SUBSTEPS 16U
#define DAK_GAME_ENGINE_MAX_BACKLOG_TICKS 64U
#define DAK_GAME_ENGINE_MAX_ENTITIES 1048576U
#define DAK_GAME_ENGINE_MAX_QUEUE_CAPACITY 65536U
#define DAK_GAME_ENGINE_TICK_UNITS UINT64_C(1000000000)

typedef enum DakGameStatus {
    DAK_GAME_OK = 0,
    DAK_GAME_INVALID_ARGUMENT,
    DAK_GAME_ABI_MISMATCH,
    DAK_GAME_NOT_INITIALIZED,
    DAK_GAME_CAPACITY,
    DAK_GAME_NOT_FOUND,
    DAK_GAME_STALE_HANDLE,
    DAK_GAME_QUEUE_FULL,
    DAK_GAME_QUEUE_EMPTY,
    DAK_GAME_STALE_SEQUENCE,
    DAK_GAME_CLOCK_JUMP,
    DAK_GAME_BACKPRESSURE,
    DAK_GAME_NUMERIC_OVERFLOW,
    DAK_GAME_SEQUENCE_EXHAUSTED,
    DAK_GAME_BUFFER_TOO_SMALL
} DakGameStatus;

typedef enum DakGameComponent {
    DAK_GAME_COMPONENT_TRANSFORM = UINT32_C(1) << 0,
    DAK_GAME_COMPONENT_VELOCITY = UINT32_C(1) << 1,
    DAK_GAME_COMPONENT_SPRITE = UINT32_C(1) << 2
} DakGameComponent;

typedef enum DakGameInputKind {
    DAK_GAME_INPUT_KEY = 1,
    DAK_GAME_INPUT_BUTTON = 2,
    DAK_GAME_INPUT_AXIS = 3,
    DAK_GAME_INPUT_POINTER = 4,
    DAK_GAME_INPUT_DEVICE_ADDED = 5,
    DAK_GAME_INPUT_DEVICE_REMOVED = 6
} DakGameInputKind;

typedef enum DakGameEventKind {
    DAK_GAME_EVENT_ENTITY_CREATED = 1,
    DAK_GAME_EVENT_ENTITY_DESTROYED = 2,
    DAK_GAME_EVENT_AUDIO_CUE = 3
} DakGameEventKind;

typedef struct DakGameEntity {
    uint64_t world_generation;
    uint32_t index;
    uint32_t generation;
} DakGameEntity;

/* Q16.16 fixed-point values. No floating-point value is used in simulation state. */
typedef struct DakGameTransform {
    int32_t x_q16;
    int32_t y_q16;
    int32_t rotation_turns_q16;
    int32_t scale_x_q16;
    int32_t scale_y_q16;
} DakGameTransform;

typedef struct DakGameVelocity {
    int32_t x_units_per_second_q16;
    int32_t y_units_per_second_q16;
} DakGameVelocity;

/* asset_id is an opaque host-issued resource identity, not a pointer or permission. */
typedef struct DakGameSprite {
    uint64_t asset_id;
    uint32_t tint_argb;
    int32_t layer;
} DakGameSprite;

typedef struct DakGameEntitySlot {
    uint32_t generation;
    uint32_t component_mask;
    uint8_t active;
    uint8_t retired;
    uint16_t reserved;
    DakGameTransform transform;
    DakGameVelocity velocity;
    DakGameSprite sprite;
    int64_t velocity_remainder_x;
    int64_t velocity_remainder_y;
} DakGameEntitySlot;

typedef struct DakGameWorldConfig {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t tick_rate_hz;
    uint32_t max_substeps_per_advance;
    uint32_t max_backlog_ticks;
    uint32_t reserved;
    uint64_t max_frame_delta_ns;
    uint64_t world_generation;
} DakGameWorldConfig;

typedef struct DakGameInputEvent {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t kind;
    uint32_t reserved0;
    uint64_t sequence;
    uint64_t captured_monotonic_ns;
    uint64_t device_id;
    uint32_t code;
    int32_t value_x;
    int32_t value_y;
    uint32_t reserved1;
} DakGameInputEvent;

typedef struct DakGameEvent {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t kind;
    uint32_t reserved0;
    uint64_t sequence;
    uint64_t world_generation;
    uint64_t tick_index;
    DakGameEntity entity;
    uint64_t asset_id;
    uint32_t volume_permille;
    int32_t pan_permille;
    uint32_t loop;
    uint32_t reserved1;
} DakGameEvent;

typedef struct DakGameRenderItem {
    DakGameEntity entity;
    DakGameTransform transform;
    DakGameSprite sprite;
} DakGameRenderItem;

typedef struct DakGameAdvanceReport {
    uint32_t struct_size;
    uint32_t steps_completed;
    uint64_t tick_index;
    uint64_t backlog_ticks;
    uint64_t accumulator_units;
} DakGameAdvanceReport;

/*
 * Caller-owned, single-writer world. The runtime performs no allocation and
 * takes no locks. The host must serialize all API calls for a given world.
 */
typedef struct DakGameWorld {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t initialized;
    uint32_t entity_capacity;
    uint32_t input_capacity;
    uint32_t event_capacity;
    uint32_t input_head;
    uint32_t input_count;
    uint32_t event_head;
    uint32_t event_count;
    uint64_t world_generation;
    uint64_t tick_index;
    uint64_t accumulator_units;
    uint64_t last_input_sequence;
    uint64_t last_input_timestamp_ns;
    uint64_t next_event_sequence;
    DakGameWorldConfig config;
    DakGameEntitySlot *entities;
    DakGameInputEvent *inputs;
    DakGameEvent *events;
} DakGameWorld;

const char *dak_game_status_name(DakGameStatus status);

DakGameStatus dak_game_world_init(
    DakGameWorld *world,
    const DakGameWorldConfig *config,
    DakGameEntitySlot *entities,
    uint32_t entity_capacity,
    DakGameInputEvent *inputs,
    uint32_t input_capacity,
    DakGameEvent *events,
    uint32_t event_capacity
);
DakGameStatus dak_game_world_shutdown(DakGameWorld *world);

DakGameStatus dak_game_entity_create(DakGameWorld *world, DakGameEntity *entity_out);
DakGameStatus dak_game_entity_destroy(DakGameWorld *world, DakGameEntity entity);
DakGameStatus dak_game_entity_set_transform(
    DakGameWorld *world, DakGameEntity entity, const DakGameTransform *transform
);
DakGameStatus dak_game_entity_get_transform(
    const DakGameWorld *world, DakGameEntity entity, DakGameTransform *transform_out
);
DakGameStatus dak_game_entity_set_velocity(
    DakGameWorld *world, DakGameEntity entity, const DakGameVelocity *velocity
);
DakGameStatus dak_game_entity_remove_velocity(DakGameWorld *world, DakGameEntity entity);
DakGameStatus dak_game_entity_set_sprite(
    DakGameWorld *world, DakGameEntity entity, const DakGameSprite *sprite
);
DakGameStatus dak_game_entity_remove_sprite(DakGameWorld *world, DakGameEntity entity);

DakGameStatus dak_game_input_push(DakGameWorld *world, const DakGameInputEvent *event);
DakGameStatus dak_game_input_pop(DakGameWorld *world, DakGameInputEvent *event_out);
DakGameStatus dak_game_event_pop(DakGameWorld *world, DakGameEvent *event_out);
DakGameStatus dak_game_audio_emit(
    DakGameWorld *world,
    DakGameEntity entity,
    uint64_t asset_id,
    uint32_t volume_permille,
    int32_t pan_permille,
    uint32_t loop
);

DakGameStatus dak_game_world_advance(
    DakGameWorld *world,
    uint64_t elapsed_ns,
    DakGameAdvanceReport *report_out
);
DakGameStatus dak_game_world_build_render_snapshot(
    const DakGameWorld *world,
    DakGameRenderItem *items,
    size_t item_capacity,
    size_t *required_count_out
);
DakGameStatus dak_game_world_state_digest(
    const DakGameWorld *world,
    uint64_t *digest_out
);

#ifdef __cplusplus
}
#endif

#endif
