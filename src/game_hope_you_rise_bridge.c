#include "dak/game/hope_you_rise_bridge.h"

#include <stdint.h>

#define DAK_GAME_HYR_KNOWN_COMPONENTS \
    ((uint32_t)DAK_GAME_COMPONENT_TRANSFORM | \
     (uint32_t)DAK_GAME_COMPONENT_VELOCITY | \
     (uint32_t)DAK_GAME_COMPONENT_SPRITE)
#define DAK_GAME_HYR_REQUIRED_COMPONENTS \
    ((uint32_t)DAK_GAME_COMPONENT_TRANSFORM | \
     (uint32_t)DAK_GAME_COMPONENT_SPRITE)

typedef struct DakGameHyrMemoryRange {
    uintptr_t begin;
    uintptr_t end;
} DakGameHyrMemoryRange;

static int hyr_range_make(const void *pointer, size_t count, size_t element_size,
                          size_t alignment, DakGameHyrMemoryRange *range_out) {
    uintptr_t begin;
    size_t bytes;
    if (pointer == NULL || range_out == NULL || count == 0U || element_size == 0U) {
        return 0;
    }
    if (alignment == 0U || (alignment & (alignment - 1U)) != 0U) return 0;
    begin = (uintptr_t)pointer;
    if ((begin % (uintptr_t)alignment) != 0U ||
        count > SIZE_MAX / element_size) {
        return 0;
    }
    bytes = count * element_size;
    if ((uintmax_t)bytes > (uintmax_t)(UINTPTR_MAX - begin)) return 0;
    range_out->begin = begin;
    range_out->end = begin + (uintptr_t)bytes;
    return 1;
}

static int hyr_ranges_overlap(DakGameHyrMemoryRange left,
                              DakGameHyrMemoryRange right) {
    return left.begin < right.end && right.begin < left.end;
}

static int hyr_snapshot_descriptor_separate(const DakGameWorld *world,
                                             const DakGameHyrSnapshot *snapshot) {
    DakGameHyrMemoryRange descriptor;
    DakGameHyrMemoryRange source;
    size_t i;
    const void *source_pointers[4] = {
        world, world->entities, world->inputs, world->events
    };
    const size_t source_sizes[4] = {
        sizeof(*world),
        (size_t)world->entity_capacity * sizeof(*world->entities),
        (size_t)world->input_capacity * sizeof(*world->inputs),
        (size_t)world->event_capacity * sizeof(*world->events)
    };
    const size_t source_alignments[4] = {
        _Alignof(DakGameWorld),
        _Alignof(DakGameEntitySlot),
        _Alignof(DakGameInputEvent),
        _Alignof(DakGameEvent)
    };

    if (!hyr_range_make(snapshot, 1U, sizeof(*snapshot),
                        _Alignof(DakGameHyrSnapshot), &descriptor)) {
        return 0;
    }
    for (i = 0U; i < 4U; ++i) {
        if (!hyr_range_make(source_pointers[i], 1U, source_sizes[i],
                            source_alignments[i], &source) ||
            hyr_ranges_overlap(descriptor, source)) {
            return 0;
        }
    }
    return 1;
}

static int hyr_snapshot_arrays_valid(const DakGameWorld *world,
                                     const DakGameHyrSnapshot *snapshot) {
    DakGameHyrMemoryRange outputs[7];
    DakGameHyrMemoryRange sources[5];
    size_t i;
    size_t j;

    if (snapshot->capacity == 0U) return 1;
    if (snapshot->capacity > (size_t)DAK_GAME_HYR_MAX_RENDER_ENTITIES) return 0;

    if (!hyr_range_make(snapshot->entities, snapshot->capacity,
                        sizeof(*snapshot->entities), _Alignof(DakGameHyrEntity),
                        &outputs[0]) ||
        !hyr_range_make(snapshot->transforms, snapshot->capacity,
                        sizeof(*snapshot->transforms), _Alignof(DakGameTransform),
                        &outputs[1]) ||
        !hyr_range_make(snapshot->resource_ids, snapshot->capacity,
                        sizeof(*snapshot->resource_ids), _Alignof(uint64_t),
                        &outputs[2]) ||
        !hyr_range_make(snapshot->material_ids, snapshot->capacity,
                        sizeof(*snapshot->material_ids), _Alignof(uint64_t),
                        &outputs[3]) ||
        !hyr_range_make(snapshot->visual_kinds, snapshot->capacity,
                        sizeof(*snapshot->visual_kinds), _Alignof(uint32_t),
                        &outputs[4]) ||
        !hyr_range_make(snapshot->tints_argb, snapshot->capacity,
                        sizeof(*snapshot->tints_argb), _Alignof(uint32_t),
                        &outputs[5]) ||
        !hyr_range_make(snapshot->render_layers, snapshot->capacity,
                        sizeof(*snapshot->render_layers), _Alignof(int32_t),
                        &outputs[6])) {
        return 0;
    }

    if (!hyr_range_make(snapshot, 1U, sizeof(*snapshot),
                        _Alignof(DakGameHyrSnapshot), &sources[0]) ||
        !hyr_range_make(world, 1U, sizeof(*world),
                        _Alignof(DakGameWorld), &sources[1]) ||
        !hyr_range_make(world->entities, world->entity_capacity,
                        sizeof(*world->entities), _Alignof(DakGameEntitySlot),
                        &sources[2]) ||
        !hyr_range_make(world->inputs, world->input_capacity,
                        sizeof(*world->inputs), _Alignof(DakGameInputEvent),
                        &sources[3]) ||
        !hyr_range_make(world->events, world->event_capacity,
                        sizeof(*world->events), _Alignof(DakGameEvent),
                        &sources[4])) {
        return 0;
    }

    for (i = 0U; i < 7U; ++i) {
        for (j = i + 1U; j < 7U; ++j) {
            if (hyr_ranges_overlap(outputs[i], outputs[j])) return 0;
        }
        for (j = 0U; j < 5U; ++j) {
            if (hyr_ranges_overlap(outputs[i], sources[j])) return 0;
        }
    }
    return 1;
}

static DakGameStatus hyr_world_validate(const DakGameWorld *world) {
    uint32_t index;
    if (world == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (world->struct_size != (uint32_t)sizeof(*world) ||
        world->abi_major != DAK_GAME_ENGINE_ABI_MAJOR ||
        world->abi_minor > DAK_GAME_ENGINE_ABI_MINOR) {
        return DAK_GAME_ABI_MISMATCH;
    }
    if (world->initialized != 1U) return DAK_GAME_NOT_INITIALIZED;
    if (world->world_generation == 0U ||
        world->entity_capacity == 0U ||
        world->entity_capacity > DAK_GAME_ENGINE_MAX_ENTITIES ||
        world->input_capacity == 0U ||
        world->input_capacity > DAK_GAME_ENGINE_MAX_QUEUE_CAPACITY ||
        world->event_capacity == 0U ||
        world->event_capacity > DAK_GAME_ENGINE_MAX_QUEUE_CAPACITY ||
        world->entities == NULL || world->inputs == NULL || world->events == NULL) {
        return DAK_GAME_INVALID_ARGUMENT;
    }
    if (world->config.struct_size != (uint32_t)sizeof(world->config) ||
        world->config.abi_major != DAK_GAME_ENGINE_ABI_MAJOR ||
        world->config.abi_minor > DAK_GAME_ENGINE_ABI_MINOR ||
        world->config.world_generation != world->world_generation ||
        world->config.tick_rate_hz == 0U ||
        world->config.tick_rate_hz > DAK_GAME_ENGINE_MAX_TICK_HZ) {
        return DAK_GAME_ABI_MISMATCH;
    }

    for (index = 0U; index < world->entity_capacity; ++index) {
        const DakGameEntitySlot *slot = &world->entities[index];
        if (slot->active > 1U || slot->retired > 1U || slot->reserved != 0U ||
            (slot->component_mask & ~DAK_GAME_HYR_KNOWN_COMPONENTS) != 0U ||
            (slot->active == 1U && slot->retired == 1U) ||
            (slot->retired == 0U && slot->generation == 0U)) {
            return DAK_GAME_INVALID_ARGUMENT;
        }
        if (slot->active == 1U) {
            if ((slot->component_mask & DAK_GAME_HYR_REQUIRED_COMPONENTS) ==
                    DAK_GAME_HYR_REQUIRED_COMPONENTS &&
                slot->sprite.asset_id == 0U) {
                return DAK_GAME_INVALID_ARGUMENT;
            }
        }
    }
    return DAK_GAME_OK;
}

DakGameStatus dak_game_world_build_hyr_snapshot(
    const DakGameWorld *world,
    DakGameHyrSnapshot *snapshot
) {
    DakGameStatus status;
    size_t required = 0U;
    size_t output_index = 0U;
    uint32_t slot_index;

    if (snapshot == NULL) return DAK_GAME_INVALID_ARGUMENT;
    if (snapshot->struct_size != (uint32_t)sizeof(*snapshot) ||
        snapshot->abi_major != DAK_GAME_HYR_BRIDGE_ABI_MAJOR ||
        snapshot->abi_minor > DAK_GAME_HYR_BRIDGE_ABI_MINOR) {
        return DAK_GAME_ABI_MISMATCH;
    }

    status = hyr_world_validate(world);
    if (status != DAK_GAME_OK) return status;
    if (!hyr_snapshot_descriptor_separate(world, snapshot)) {
        return DAK_GAME_INVALID_ARGUMENT;
    }
    if (snapshot->capacity > (size_t)DAK_GAME_HYR_MAX_RENDER_ENTITIES) {
        return DAK_GAME_CAPACITY;
    }

    /* Count and validate before touching caller-owned output arrays. */
    for (slot_index = 0U; slot_index < world->entity_capacity; ++slot_index) {
        const DakGameEntitySlot *slot = &world->entities[slot_index];
        if (slot->active == 1U &&
            (slot->component_mask & DAK_GAME_HYR_REQUIRED_COMPONENTS) ==
                DAK_GAME_HYR_REQUIRED_COMPONENTS) {
            ++required;
        }
    }

    snapshot->source_world_generation = world->world_generation;
    snapshot->count = required;
    if (required == 0U) return DAK_GAME_OK;
    if (required > snapshot->capacity) return DAK_GAME_BUFFER_TOO_SMALL;
    if (!hyr_snapshot_arrays_valid(world, snapshot)) {
        return DAK_GAME_INVALID_ARGUMENT;
    }

    for (slot_index = 0U; slot_index < world->entity_capacity; ++slot_index) {
        const DakGameEntitySlot *slot = &world->entities[slot_index];
        DakGameHyrEntity *entity_out;
        if (slot->active != 1U ||
            (slot->component_mask & DAK_GAME_HYR_REQUIRED_COMPONENTS) !=
                DAK_GAME_HYR_REQUIRED_COMPONENTS) {
            continue;
        }

        entity_out = &snapshot->entities[output_index];
        entity_out->slot_index = slot_index;
        entity_out->slot_generation = slot->generation;
        snapshot->transforms[output_index] = slot->transform;
        snapshot->resource_ids[output_index] = slot->sprite.asset_id;
        snapshot->material_ids[output_index] = DAK_GAME_HYR_DEFAULT_MATERIAL_ID;
        snapshot->visual_kinds[output_index] = (uint32_t)DAK_GAME_HYR_VISUAL_SPRITE;
        snapshot->tints_argb[output_index] = slot->sprite.tint_argb;
        snapshot->render_layers[output_index] = slot->sprite.layer;
        ++output_index;
    }

    return DAK_GAME_OK;
}
