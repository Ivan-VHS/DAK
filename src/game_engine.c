#include "dak/game/engine.h"

#include <limits.h>
#include <string.h>

#define DAK_GAME_KNOWN_COMPONENTS (DAK_GAME_COMPONENT_TRANSFORM | DAK_GAME_COMPONENT_VELOCITY | DAK_GAME_COMPONENT_SPRITE)

static int address_range_valid(const void *address, size_t bytes) {
    const uintptr_t start = (uintptr_t)address;
    if (address == NULL || bytes == 0U) return 0;
    return (uintmax_t)bytes <= (uintmax_t)(UINTPTR_MAX - start);
}

static int ranges_overlap(const void *left, size_t left_bytes,
                          const void *right, size_t right_bytes) {
    const uintptr_t left_start = (uintptr_t)left;
    const uintptr_t right_start = (uintptr_t)right;
    const uintptr_t left_end = left_start + (uintptr_t)left_bytes;
    const uintptr_t right_end = right_start + (uintptr_t)right_bytes;
    return left_start < right_end && right_start < left_end;
}

static int checked_array_bytes(uint32_t count, size_t item_size, size_t *bytes_out) {
    if (bytes_out == NULL || count == 0U || item_size == 0U) return 0;
    if ((size_t)count > SIZE_MAX / item_size) return 0;
    *bytes_out = (size_t)count * item_size;
    return 1;
}

static int world_valid(const DakGameWorld *world) {
    return world != NULL &&
           world->struct_size == (uint32_t)sizeof(*world) &&
           world->abi_major == DAK_GAME_ENGINE_ABI_MAJOR &&
           world->abi_minor <= DAK_GAME_ENGINE_ABI_MINOR &&
           world->initialized == 1U &&
           world->entities != NULL && world->inputs != NULL && world->events != NULL &&
           world->entity_capacity > 0U &&
           world->input_capacity > 0U &&
           world->event_capacity > 0U;
}

static int entity_resolve(const DakGameWorld *world, DakGameEntity entity,
                          DakGameEntitySlot **slot_out) {
    DakGameEntitySlot *slot;
    if (!world_valid(world) || slot_out == NULL) return 0;
    if (entity.world_generation != world->world_generation ||
        entity.generation == 0U || entity.index >= world->entity_capacity) {
        return 0;
    }
    slot = &world->entities[entity.index];
    if (slot->active != 1U || slot->generation != entity.generation) return 0;
    *slot_out = slot;
    return 1;
}

static uint64_t hash_byte(uint64_t hash, uint8_t value) {
    return (hash ^ (uint64_t)value) * UINT64_C(1099511628211);
}

static uint64_t hash_u32(uint64_t hash, uint32_t value) {
    for (uint32_t shift = 0U; shift < 32U; shift += 8U) {
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    }
    return hash;
}

static uint64_t hash_u64(uint64_t hash, uint64_t value) {
    for (uint32_t shift = 0U; shift < 64U; shift += 8U) {
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    }
    return hash;
}

static uint64_t hash_i32(uint64_t hash, int32_t value) {
    return hash_u32(hash, (uint32_t)value);
}

static void report_fill(const DakGameWorld *world, uint32_t steps,
                        DakGameAdvanceReport *report_out) {
    report_out->struct_size = (uint32_t)sizeof(*report_out);
    report_out->steps_completed = steps;
    report_out->tick_index = world->tick_index;
    report_out->backlog_ticks =
        world->accumulator_units / DAK_GAME_ENGINE_TICK_UNITS;
    report_out->accumulator_units = world->accumulator_units;
}

static DakGameStatus event_enqueue(
    DakGameWorld *world,
    uint32_t kind,
    DakGameEntity entity,
    uint64_t asset_id,
    uint32_t volume_permille,
    int32_t pan_permille,
    uint32_t loop
) {
    uint32_t position;
    DakGameEvent *event;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (world->event_count >= world->event_capacity) return DAK_GAME_QUEUE_FULL;
    if (world->next_event_sequence == 0U ||
        world->next_event_sequence == UINT64_MAX) {
        return DAK_GAME_SEQUENCE_EXHAUSTED;
    }

    position = (world->event_head + world->event_count) % world->event_capacity;
    event = &world->events[position];
    memset(event, 0, sizeof(*event));
    event->struct_size = (uint32_t)sizeof(*event);
    event->abi_major = DAK_GAME_ENGINE_ABI_MAJOR;
    event->abi_minor = DAK_GAME_ENGINE_ABI_MINOR;
    event->kind = kind;
    event->sequence = world->next_event_sequence;
    event->world_generation = world->world_generation;
    event->tick_index = world->tick_index;
    event->entity = entity;
    event->asset_id = asset_id;
    event->volume_permille = volume_permille;
    event->pan_permille = pan_permille;
    event->loop = loop;
    ++world->next_event_sequence;
    ++world->event_count;
    return DAK_GAME_OK;
}

const char *dak_game_status_name(DakGameStatus status) {
    switch (status) {
        case DAK_GAME_OK: return "ok";
        case DAK_GAME_INVALID_ARGUMENT: return "invalid argument";
        case DAK_GAME_ABI_MISMATCH: return "ABI mismatch";
        case DAK_GAME_NOT_INITIALIZED: return "world not initialized";
        case DAK_GAME_CAPACITY: return "capacity limit reached";
        case DAK_GAME_NOT_FOUND: return "entity or component not found";
        case DAK_GAME_STALE_HANDLE: return "stale entity handle";
        case DAK_GAME_QUEUE_FULL: return "bounded queue is full";
        case DAK_GAME_QUEUE_EMPTY: return "bounded queue is empty";
        case DAK_GAME_STALE_SEQUENCE: return "stale input sequence or timestamp";
        case DAK_GAME_CLOCK_JUMP: return "elapsed time exceeds configured frame bound";
        case DAK_GAME_BACKPRESSURE: return "simulation backlog requires backpressure";
        case DAK_GAME_NUMERIC_OVERFLOW: return "fixed-point simulation overflow";
        case DAK_GAME_SEQUENCE_EXHAUSTED: return "monotonic sequence exhausted";
        case DAK_GAME_BUFFER_TOO_SMALL: return "output buffer is too small";
        default: return "unknown game status";
    }
}

DakGameStatus dak_game_world_init(
    DakGameWorld *world,
    const DakGameWorldConfig *config,
    DakGameEntitySlot *entities,
    uint32_t entity_capacity,
    DakGameInputEvent *inputs,
    uint32_t input_capacity,
    DakGameEvent *events,
    uint32_t event_capacity
) {
    size_t world_bytes, config_bytes, entity_bytes, input_bytes, event_bytes;
    uint32_t index;

    if (world == NULL || config == NULL || entities == NULL ||
        inputs == NULL || events == NULL) {
        return DAK_GAME_INVALID_ARGUMENT;
    }
    if (config->struct_size != (uint32_t)sizeof(*config)) return DAK_GAME_ABI_MISMATCH;
    if (config->abi_major != DAK_GAME_ENGINE_ABI_MAJOR ||
        config->abi_minor > DAK_GAME_ENGINE_ABI_MINOR) {
        return DAK_GAME_ABI_MISMATCH;
    }
    if (config->reserved != 0U || config->world_generation == 0U ||
        config->tick_rate_hz == 0U ||
        config->tick_rate_hz > DAK_GAME_ENGINE_MAX_TICK_HZ ||
        config->max_substeps_per_advance == 0U ||
        config->max_substeps_per_advance > DAK_GAME_ENGINE_MAX_SUBSTEPS ||
        config->max_backlog_ticks < config->max_substeps_per_advance ||
        config->max_backlog_ticks > DAK_GAME_ENGINE_MAX_BACKLOG_TICKS ||
        config->max_frame_delta_ns == 0U ||
        config->max_frame_delta_ns > DAK_GAME_ENGINE_MAX_FRAME_DELTA_NS) {
        return DAK_GAME_INVALID_ARGUMENT;
    }
    if (entity_capacity == 0U || entity_capacity > DAK_GAME_ENGINE_MAX_ENTITIES ||
        input_capacity == 0U || input_capacity > DAK_GAME_ENGINE_MAX_QUEUE_CAPACITY ||
        event_capacity == 0U || event_capacity > DAK_GAME_ENGINE_MAX_QUEUE_CAPACITY) {
        return DAK_GAME_CAPACITY;
    }
    if (((uintptr_t)world % (uintptr_t)_Alignof(DakGameWorld)) != 0U ||
        ((uintptr_t)config % (uintptr_t)_Alignof(DakGameWorldConfig)) != 0U ||
        ((uintptr_t)entities % (uintptr_t)_Alignof(DakGameEntitySlot)) != 0U ||
        ((uintptr_t)inputs % (uintptr_t)_Alignof(DakGameInputEvent)) != 0U ||
        ((uintptr_t)events % (uintptr_t)_Alignof(DakGameEvent)) != 0U) {
        return DAK_GAME_INVALID_ARGUMENT;
    }
    world_bytes = sizeof(*world);
    config_bytes = sizeof(*config);
    if (!checked_array_bytes(entity_capacity, sizeof(*entities), &entity_bytes) ||
        !checked_array_bytes(input_capacity, sizeof(*inputs), &input_bytes) ||
        !checked_array_bytes(event_capacity, sizeof(*events), &event_bytes) ||
        !address_range_valid(world, world_bytes) ||
        !address_range_valid(config, config_bytes) ||
        !address_range_valid(entities, entity_bytes) ||
        !address_range_valid(inputs, input_bytes) ||
        !address_range_valid(events, event_bytes)) {
        return DAK_GAME_INVALID_ARGUMENT;
    }

    if (ranges_overlap(world, world_bytes, config, config_bytes) ||
        ranges_overlap(world, world_bytes, entities, entity_bytes) ||
        ranges_overlap(world, world_bytes, inputs, input_bytes) ||
        ranges_overlap(world, world_bytes, events, event_bytes) ||
        ranges_overlap(config, config_bytes, entities, entity_bytes) ||
        ranges_overlap(config, config_bytes, inputs, input_bytes) ||
        ranges_overlap(config, config_bytes, events, event_bytes) ||
        ranges_overlap(entities, entity_bytes, inputs, input_bytes) ||
        ranges_overlap(entities, entity_bytes, events, event_bytes) ||
        ranges_overlap(inputs, input_bytes, events, event_bytes)) {
        return DAK_GAME_INVALID_ARGUMENT;
    }

    memset(world, 0, sizeof(*world));
    memset(entities, 0, entity_bytes);
    memset(inputs, 0, input_bytes);
    memset(events, 0, event_bytes);
    for (index = 0U; index < entity_capacity; ++index) {
        entities[index].generation = 1U;
    }

    world->struct_size = (uint32_t)sizeof(*world);
    world->abi_major = DAK_GAME_ENGINE_ABI_MAJOR;
    world->abi_minor = DAK_GAME_ENGINE_ABI_MINOR;
    world->initialized = 1U;
    world->entity_capacity = entity_capacity;
    world->input_capacity = input_capacity;
    world->event_capacity = event_capacity;
    world->world_generation = config->world_generation;
    world->next_event_sequence = 1U;
    world->config = *config;
    world->entities = entities;
    world->inputs = inputs;
    world->events = events;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_world_shutdown(DakGameWorld *world) {
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    memset(world, 0, sizeof(*world));
    return DAK_GAME_OK;
}

DakGameStatus dak_game_entity_create(DakGameWorld *world, DakGameEntity *entity_out) {
    uint32_t index;
    DakGameEntity entity;
    DakGameEntitySlot *slot;
    DakGameStatus status;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (entity_out == NULL) return DAK_GAME_INVALID_ARGUMENT;

    for (index = 0U; index < world->entity_capacity; ++index) {
        if (world->entities[index].active == 0U &&
            world->entities[index].retired == 0U) break;
    }
    if (index >= world->entity_capacity) return DAK_GAME_CAPACITY;
    slot = &world->entities[index];
    if (slot->generation == 0U) return DAK_GAME_SEQUENCE_EXHAUSTED;

    entity.world_generation = world->world_generation;
    entity.index = index;
    entity.generation = slot->generation;
    status = event_enqueue(world, DAK_GAME_EVENT_ENTITY_CREATED,
                           entity, 0U, 0U, 0, 0U);
    if (status != DAK_GAME_OK) return status;

    memset(slot, 0, sizeof(*slot));
    slot->generation = entity.generation;
    slot->active = 1U;
    *entity_out = entity;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_entity_destroy(DakGameWorld *world, DakGameEntity entity) {
    DakGameEntitySlot *slot = NULL;
    DakGameStatus status;
    uint32_t next_generation;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (!entity_resolve(world, entity, &slot)) return DAK_GAME_STALE_HANDLE;

    status = event_enqueue(world, DAK_GAME_EVENT_ENTITY_DESTROYED,
                           entity, 0U, 0U, 0, 0U);
    if (status != DAK_GAME_OK) return status;

    next_generation = slot->generation;
    memset(slot, 0, sizeof(*slot));
    if (next_generation == UINT32_MAX) {
        slot->generation = UINT32_MAX;
        slot->retired = 1U;
    } else {
        slot->generation = next_generation + 1U;
    }
    return DAK_GAME_OK;
}

DakGameStatus dak_game_entity_set_transform(
    DakGameWorld *world, DakGameEntity entity, const DakGameTransform *transform
) {
    DakGameEntitySlot *slot = NULL;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (transform == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (!entity_resolve(world, entity, &slot)) return DAK_GAME_STALE_HANDLE;
    slot->transform = *transform;
    slot->component_mask |= (uint32_t)DAK_GAME_COMPONENT_TRANSFORM;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_entity_get_transform(
    const DakGameWorld *world, DakGameEntity entity, DakGameTransform *transform_out
) {
    DakGameEntitySlot *slot = NULL;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (transform_out == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (!entity_resolve(world, entity, &slot)) return DAK_GAME_STALE_HANDLE;
    if ((slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_TRANSFORM) == 0U) {
        return DAK_GAME_NOT_FOUND;
    }
    *transform_out = slot->transform;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_entity_set_velocity(
    DakGameWorld *world, DakGameEntity entity, const DakGameVelocity *velocity
) {
    DakGameEntitySlot *slot = NULL;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (velocity == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (!entity_resolve(world, entity, &slot)) return DAK_GAME_STALE_HANDLE;
    if ((slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_TRANSFORM) == 0U) {
        return DAK_GAME_NOT_FOUND;
    }
    slot->velocity = *velocity;
    slot->velocity_remainder_x = 0;
    slot->velocity_remainder_y = 0;
    slot->component_mask |= (uint32_t)DAK_GAME_COMPONENT_VELOCITY;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_entity_remove_velocity(DakGameWorld *world, DakGameEntity entity) {
    DakGameEntitySlot *slot = NULL;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (!entity_resolve(world, entity, &slot)) return DAK_GAME_STALE_HANDLE;
    if ((slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_VELOCITY) == 0U) {
        return DAK_GAME_NOT_FOUND;
    }
    slot->component_mask &= ~(uint32_t)DAK_GAME_COMPONENT_VELOCITY;
    memset(&slot->velocity, 0, sizeof(slot->velocity));
    slot->velocity_remainder_x = 0;
    slot->velocity_remainder_y = 0;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_entity_set_sprite(
    DakGameWorld *world, DakGameEntity entity, const DakGameSprite *sprite
) {
    DakGameEntitySlot *slot = NULL;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (sprite == NULL || sprite->asset_id == 0U) return DAK_GAME_INVALID_ARGUMENT;
    if (!entity_resolve(world, entity, &slot)) return DAK_GAME_STALE_HANDLE;
    slot->sprite = *sprite;
    slot->component_mask |= (uint32_t)DAK_GAME_COMPONENT_SPRITE;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_entity_remove_sprite(DakGameWorld *world, DakGameEntity entity) {
    DakGameEntitySlot *slot = NULL;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (!entity_resolve(world, entity, &slot)) return DAK_GAME_STALE_HANDLE;
    if ((slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_SPRITE) == 0U) {
        return DAK_GAME_NOT_FOUND;
    }
    slot->component_mask &= ~(uint32_t)DAK_GAME_COMPONENT_SPRITE;
    memset(&slot->sprite, 0, sizeof(slot->sprite));
    return DAK_GAME_OK;
}

DakGameStatus dak_game_input_push(DakGameWorld *world, const DakGameInputEvent *event) {
    uint32_t position;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (event == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (event->struct_size != (uint32_t)sizeof(*event) ||
        event->abi_major != DAK_GAME_ENGINE_ABI_MAJOR ||
        event->abi_minor > DAK_GAME_ENGINE_ABI_MINOR) {
        return DAK_GAME_ABI_MISMATCH;
    }
    if (event->reserved0 != 0U || event->reserved1 != 0U ||
        event->device_id == 0U || event->sequence == 0U ||
        event->kind < (uint32_t)DAK_GAME_INPUT_KEY ||
        event->kind > (uint32_t)DAK_GAME_INPUT_DEVICE_REMOVED) {
        return DAK_GAME_INVALID_ARGUMENT;
    }
    if (world->input_count >= world->input_capacity) return DAK_GAME_QUEUE_FULL;
    if (event->sequence <= world->last_input_sequence ||
        event->captured_monotonic_ns < world->last_input_timestamp_ns) {
        return DAK_GAME_STALE_SEQUENCE;
    }

    position = (world->input_head + world->input_count) % world->input_capacity;
    world->inputs[position] = *event;
    ++world->input_count;
    world->last_input_sequence = event->sequence;
    world->last_input_timestamp_ns = event->captured_monotonic_ns;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_input_pop(DakGameWorld *world, DakGameInputEvent *event_out) {
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (event_out == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (world->input_count == 0U) return DAK_GAME_QUEUE_EMPTY;
    *event_out = world->inputs[world->input_head];
    memset(&world->inputs[world->input_head], 0, sizeof(world->inputs[world->input_head]));
    world->input_head = (world->input_head + 1U) % world->input_capacity;
    --world->input_count;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_event_pop(DakGameWorld *world, DakGameEvent *event_out) {
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (event_out == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (world->event_count == 0U) return DAK_GAME_QUEUE_EMPTY;
    *event_out = world->events[world->event_head];
    memset(&world->events[world->event_head], 0, sizeof(world->events[world->event_head]));
    world->event_head = (world->event_head + 1U) % world->event_capacity;
    --world->event_count;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_audio_emit(
    DakGameWorld *world,
    DakGameEntity entity,
    uint64_t asset_id,
    uint32_t volume_permille,
    int32_t pan_permille,
    uint32_t loop
) {
    DakGameEntitySlot *slot = NULL;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (asset_id == 0U || volume_permille > 1000U ||
        pan_permille < -1000 || pan_permille > 1000 || loop > 1U) {
        return DAK_GAME_INVALID_ARGUMENT;
    }
    if (!entity_resolve(world, entity, &slot)) return DAK_GAME_STALE_HANDLE;
    (void)slot;
    return event_enqueue(world, DAK_GAME_EVENT_AUDIO_CUE, entity,
                         asset_id, volume_permille, pan_permille, loop);
}

static DakGameStatus advance_one_tick(DakGameWorld *world) {
    const int64_t tick_rate = (int64_t)world->config.tick_rate_hz;
    uint32_t index;
    if (world->tick_index == UINT64_MAX) return DAK_GAME_SEQUENCE_EXHAUSTED;

    /* Preflight the entire tick so one overflowing entity cannot partially mutate it. */
    for (index = 0U; index < world->entity_capacity; ++index) {
        const DakGameEntitySlot *slot = &world->entities[index];
        if (slot->active != 1U ||
            (slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_TRANSFORM) == 0U ||
            (slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_VELOCITY) == 0U) {
            continue;
        }
        {
            const int64_t numerator_x =
                (int64_t)slot->velocity.x_units_per_second_q16 + slot->velocity_remainder_x;
            const int64_t numerator_y =
                (int64_t)slot->velocity.y_units_per_second_q16 + slot->velocity_remainder_y;
            const int64_t next_x = (int64_t)slot->transform.x_q16 + numerator_x / tick_rate;
            const int64_t next_y = (int64_t)slot->transform.y_q16 + numerator_y / tick_rate;
            if (next_x < INT32_MIN || next_x > INT32_MAX ||
                next_y < INT32_MIN || next_y > INT32_MAX) {
                return DAK_GAME_NUMERIC_OVERFLOW;
            }
        }
    }

    for (index = 0U; index < world->entity_capacity; ++index) {
        DakGameEntitySlot *slot = &world->entities[index];
        if (slot->active != 1U ||
            (slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_TRANSFORM) == 0U ||
            (slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_VELOCITY) == 0U) {
            continue;
        }
        {
            const int64_t numerator_x =
                (int64_t)slot->velocity.x_units_per_second_q16 + slot->velocity_remainder_x;
            const int64_t numerator_y =
                (int64_t)slot->velocity.y_units_per_second_q16 + slot->velocity_remainder_y;
            const int64_t delta_x = numerator_x / tick_rate;
            const int64_t delta_y = numerator_y / tick_rate;
            slot->transform.x_q16 = (int32_t)((int64_t)slot->transform.x_q16 + delta_x);
            slot->transform.y_q16 = (int32_t)((int64_t)slot->transform.y_q16 + delta_y);
            slot->velocity_remainder_x = numerator_x % tick_rate;
            slot->velocity_remainder_y = numerator_y % tick_rate;
        }
    }
    ++world->tick_index;
    return DAK_GAME_OK;
}

DakGameStatus dak_game_world_advance(
    DakGameWorld *world,
    uint64_t elapsed_ns,
    DakGameAdvanceReport *report_out
) {
    uint64_t scaled_elapsed;
    uint64_t maximum_accumulator;
    uint32_t steps = 0U;
    DakGameStatus status;

    if (report_out == NULL) return DAK_GAME_INVALID_ARGUMENT;
    memset(report_out, 0, sizeof(*report_out));
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (elapsed_ns > world->config.max_frame_delta_ns) {
        report_fill(world, 0U, report_out);
        return DAK_GAME_CLOCK_JUMP;
    }
    if (elapsed_ns > UINT64_MAX / (uint64_t)world->config.tick_rate_hz) {
        report_fill(world, 0U, report_out);
        return DAK_GAME_NUMERIC_OVERFLOW;
    }

    scaled_elapsed = elapsed_ns * (uint64_t)world->config.tick_rate_hz;
    maximum_accumulator =
        (uint64_t)world->config.max_backlog_ticks * DAK_GAME_ENGINE_TICK_UNITS;
    if (world->accumulator_units > maximum_accumulator ||
        scaled_elapsed > maximum_accumulator - world->accumulator_units) {
        report_fill(world, 0U, report_out);
        return DAK_GAME_BACKPRESSURE;
    }

    world->accumulator_units += scaled_elapsed;
    while (world->accumulator_units >= DAK_GAME_ENGINE_TICK_UNITS &&
           steps < world->config.max_substeps_per_advance) {
        status = advance_one_tick(world);
        if (status != DAK_GAME_OK) {
            report_fill(world, steps, report_out);
            return status;
        }
        world->accumulator_units -= DAK_GAME_ENGINE_TICK_UNITS;
        ++steps;
    }

    report_fill(world, steps, report_out);
    return report_out->backlog_ticks > 0U ? DAK_GAME_BACKPRESSURE : DAK_GAME_OK;
}

DakGameStatus dak_game_world_build_render_snapshot(
    const DakGameWorld *world,
    DakGameRenderItem *items,
    size_t item_capacity,
    size_t *required_count_out
) {
    size_t required = 0U;
    uint32_t index;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (required_count_out == NULL || (items == NULL && item_capacity != 0U)) {
        return DAK_GAME_INVALID_ARGUMENT;
    }

    for (index = 0U; index < world->entity_capacity; ++index) {
        const DakGameEntitySlot *slot = &world->entities[index];
        if (slot->active == 1U &&
            (slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_TRANSFORM) != 0U &&
            (slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_SPRITE) != 0U) {
            ++required;
        }
    }
    *required_count_out = required;
    if (item_capacity < required) return DAK_GAME_BUFFER_TOO_SMALL;

    required = 0U;
    for (index = 0U; index < world->entity_capacity; ++index) {
        const DakGameEntitySlot *slot = &world->entities[index];
        if (slot->active == 1U &&
            (slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_TRANSFORM) != 0U &&
            (slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_SPRITE) != 0U) {
            items[required].entity.world_generation = world->world_generation;
            items[required].entity.index = index;
            items[required].entity.generation = slot->generation;
            items[required].transform = slot->transform;
            items[required].sprite = slot->sprite;
            ++required;
        }
    }
    return DAK_GAME_OK;
}

DakGameStatus dak_game_world_state_digest(
    const DakGameWorld *world,
    uint64_t *digest_out
) {
    uint64_t hash = UINT64_C(14695981039346656037);
    uint32_t index;
    if (!world_valid(world)) return DAK_GAME_NOT_INITIALIZED;
    if (digest_out == NULL) return DAK_GAME_INVALID_ARGUMENT;

    hash = hash_u32(hash, DAK_GAME_ENGINE_ABI_MAJOR);
    hash = hash_u32(hash, DAK_GAME_ENGINE_ABI_MINOR);
    hash = hash_u64(hash, world->world_generation);
    hash = hash_u64(hash, world->tick_index);
    hash = hash_u32(hash, world->config.tick_rate_hz);
    for (index = 0U; index < world->entity_capacity; ++index) {
        const DakGameEntitySlot *slot = &world->entities[index];
        hash = hash_u32(hash, index);
        hash = hash_u32(hash, slot->generation);
        hash = hash_u32(hash, slot->component_mask);
        hash = hash_byte(hash, slot->active);
        hash = hash_byte(hash, slot->retired);
        if (slot->active != 1U) continue;

        if ((slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_TRANSFORM) != 0U) {
            hash = hash_i32(hash, slot->transform.x_q16);
            hash = hash_i32(hash, slot->transform.y_q16);
            hash = hash_i32(hash, slot->transform.rotation_turns_q16);
            hash = hash_i32(hash, slot->transform.scale_x_q16);
            hash = hash_i32(hash, slot->transform.scale_y_q16);
        }
        if ((slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_VELOCITY) != 0U) {
            hash = hash_i32(hash, slot->velocity.x_units_per_second_q16);
            hash = hash_i32(hash, slot->velocity.y_units_per_second_q16);
            hash = hash_u64(hash, (uint64_t)slot->velocity_remainder_x);
            hash = hash_u64(hash, (uint64_t)slot->velocity_remainder_y);
        }
        if ((slot->component_mask & (uint32_t)DAK_GAME_COMPONENT_SPRITE) != 0U) {
            hash = hash_u64(hash, slot->sprite.asset_id);
            hash = hash_u32(hash, slot->sprite.tint_argb);
            hash = hash_i32(hash, slot->sprite.layer);
        }
    }
    *digest_out = hash;
    return DAK_GAME_OK;
}
