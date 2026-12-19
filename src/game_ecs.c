#include "dak/game/ecs.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

static int ecs_valid(const DakGameEcs *ecs) {
    return ecs != NULL && ecs->initialized == 1u &&
           ecs->components != NULL && ecs->entities != NULL &&
           ecs->archetypes != NULL && ecs->archetype_entity_storage != NULL &&
           ecs->component_capacity > 0u && ecs->entity_capacity > 0u &&
           ecs->archetype_capacity > 0u;
}

static uint32_t registered_mask(const DakGameEcs *ecs) {
    if (ecs->component_count == 32u) return UINT32_MAX;
    return (UINT32_C(1) << ecs->component_count) - UINT32_C(1);
}

static DakGameEcsEntitySlot *resolve_entity(DakGameEcs *ecs,
                                            DakGameEcsEntity entity) {
    DakGameEcsEntitySlot *slot;
    if (!ecs_valid(ecs) || entity.index >= ecs->entity_capacity ||
        entity.generation == 0u) {
        return NULL;
    }
    slot = &ecs->entities[entity.index];
    if (slot->active != 1u || slot->generation != entity.generation) {
        return NULL;
    }
    return slot;
}

static const DakGameEcsEntitySlot *resolve_const_entity(
    const DakGameEcs *ecs,
    DakGameEcsEntity entity
) {
    const DakGameEcsEntitySlot *slot;
    if (!ecs_valid(ecs) || entity.index >= ecs->entity_capacity ||
        entity.generation == 0u) {
        return NULL;
    }
    slot = &ecs->entities[entity.index];
    if (slot->active != 1u || slot->generation != entity.generation) {
        return NULL;
    }
    return slot;
}

static DakGameEcsStatus get_or_create_archetype(
    DakGameEcs *ecs,
    uint32_t component_mask,
    uint32_t *index_out
) {
    uint32_t index;
    for (index = 0u; index < ecs->archetype_capacity; ++index) {
        DakGameEcsArchetype *archetype = &ecs->archetypes[index];
        if (archetype->active == 1u &&
            archetype->component_mask == component_mask) {
            *index_out = index;
            return DAK_GAME_ECS_OK;
        }
    }
    for (index = 0u; index < ecs->archetype_capacity; ++index) {
        DakGameEcsArchetype *archetype = &ecs->archetypes[index];
        if (archetype->active == 0u) {
            archetype->active = 1u;
            archetype->component_mask = component_mask;
            archetype->count = 0u;
            ++ecs->active_archetype_count;
            *index_out = index;
            return DAK_GAME_ECS_OK;
        }
    }
    return DAK_GAME_ECS_CAPACITY_EXCEEDED;
}

static void archetype_remove_member(DakGameEcs *ecs,
                                    DakGameEcsEntitySlot *entity_slot,
                                    uint32_t entity_index) {
    DakGameEcsArchetype *archetype =
        &ecs->archetypes[entity_slot->archetype_index];
    const uint32_t row = entity_slot->row_index;
    const uint32_t last_row = archetype->count - 1u;
    if (row != last_row) {
        const uint32_t moved_entity_index = archetype->entity_indices[last_row];
        archetype->entity_indices[row] = moved_entity_index;
        ecs->entities[moved_entity_index].row_index = row;
    }
    --archetype->count;
    (void)entity_index;
}

static DakGameEcsStatus move_entity_to_archetype(
    DakGameEcs *ecs,
    DakGameEcsEntity entity,
    DakGameEcsEntitySlot *entity_slot,
    uint32_t target_archetype_index
) {
    DakGameEcsArchetype *target = &ecs->archetypes[target_archetype_index];
    if (entity_slot->archetype_index == target_archetype_index) {
        return DAK_GAME_ECS_OK;
    }
    if (target->count >= ecs->entity_capacity) {
        return DAK_GAME_ECS_CAPACITY_EXCEEDED;
    }
    archetype_remove_member(ecs, entity_slot, entity.index);
    entity_slot->archetype_index = target_archetype_index;
    entity_slot->row_index = target->count;
    target->entity_indices[target->count] = entity.index;
    ++target->count;
    return DAK_GAME_ECS_OK;
}

DakGameEcsStatus dak_game_ecs_init(
    DakGameEcs *ecs,
    DakGameEcsComponentType *components,
    uint32_t component_capacity,
    DakGameEcsEntitySlot *entities,
    uint32_t entity_capacity,
    DakGameEcsArchetype *archetypes,
    uint32_t archetype_capacity,
    uint32_t *archetype_entity_storage,
    size_t archetype_entity_storage_count
) {
    size_t required_storage;
    uint32_t index;
    if (ecs == NULL || components == NULL || entities == NULL ||
        archetypes == NULL || archetype_entity_storage == NULL ||
        component_capacity == 0u || component_capacity > DAK_GAME_ECS_MAX_COMPONENTS ||
        entity_capacity == 0u || entity_capacity > DAK_GAME_ECS_MAX_ENTITIES ||
        archetype_capacity == 0u || archetype_capacity > DAK_GAME_ECS_MAX_ARCHETYPES) {
        return DAK_GAME_ECS_INVALID_ARGUMENT;
    }
    if ((size_t)archetype_capacity > SIZE_MAX / (size_t)entity_capacity) {
        return DAK_GAME_ECS_ARITHMETIC_OVERFLOW;
    }
    required_storage = (size_t)archetype_capacity * (size_t)entity_capacity;
    if (archetype_entity_storage_count < required_storage) {
        return DAK_GAME_ECS_INVALID_ARGUMENT;
    }

    memset(components, 0, (size_t)component_capacity * sizeof(*components));
    memset(entities, 0, (size_t)entity_capacity * sizeof(*entities));
    memset(archetypes, 0, (size_t)archetype_capacity * sizeof(*archetypes));
    memset(archetype_entity_storage, 0,
           required_storage * sizeof(*archetype_entity_storage));
    memset(ecs, 0, sizeof(*ecs));

    ecs->components = components;
    ecs->entities = entities;
    ecs->archetypes = archetypes;
    ecs->archetype_entity_storage = archetype_entity_storage;
    ecs->component_capacity = component_capacity;
    ecs->entity_capacity = entity_capacity;
    ecs->archetype_capacity = archetype_capacity;
    for (index = 0u; index < archetype_capacity; ++index) {
        archetypes[index].entity_indices =
            &archetype_entity_storage[(size_t)index * entity_capacity];
    }
    ecs->initialized = 1u;
    return DAK_GAME_ECS_OK;
}

DakGameEcsStatus dak_game_ecs_register_component(
    DakGameEcs *ecs,
    size_t component_size,
    size_t component_alignment,
    void *component_storage,
    size_t component_storage_bytes,
    uint32_t *component_id_out
) {
    DakGameEcsComponentType *component;
    size_t required_bytes;
    const uintptr_t storage_address = (uintptr_t)component_storage;
    if (!ecs_valid(ecs) || component_id_out == NULL ||
        component_size == 0u || component_alignment == 0u ||
        component_alignment > 64u ||
        (component_alignment & (component_alignment - 1u)) != 0u ||
        component_storage == NULL ||
        storage_address % (uintptr_t)component_alignment != 0u) {
        return DAK_GAME_ECS_INVALID_ARGUMENT;
    }
    *component_id_out = UINT32_MAX;
    if (component_size > SIZE_MAX / (size_t)ecs->entity_capacity) {
        return DAK_GAME_ECS_ARITHMETIC_OVERFLOW;
    }
    required_bytes = component_size * (size_t)ecs->entity_capacity;
    if (component_storage_bytes < required_bytes) {
        return DAK_GAME_ECS_INVALID_ARGUMENT;
    }
    if (ecs->component_count >= ecs->component_capacity ||
        ecs->component_count >= DAK_GAME_ECS_MAX_COMPONENTS) {
        return DAK_GAME_ECS_CAPACITY_EXCEEDED;
    }

    component = &ecs->components[ecs->component_count];
    component->component_id = ecs->component_count;
    component->active = 1u;
    component->component_size = component_size;
    component->component_alignment = component_alignment;
    component->storage_bytes = component_storage_bytes;
    component->storage = (unsigned char *)component_storage;
    memset(component->storage, 0, required_bytes);
    *component_id_out = ecs->component_count;
    ++ecs->component_count;
    return DAK_GAME_ECS_OK;
}

DakGameEcsStatus dak_game_ecs_entity_create(
    DakGameEcs *ecs,
    DakGameEcsEntity *entity_out
) {
    uint32_t index;
    uint32_t empty_archetype_index;
    DakGameEcsStatus status;
    if (!ecs_valid(ecs) || entity_out == NULL) {
        return DAK_GAME_ECS_INVALID_ARGUMENT;
    }
    status = get_or_create_archetype(ecs, 0u, &empty_archetype_index);
    if (status != DAK_GAME_ECS_OK) return status;
    if (ecs->archetypes[empty_archetype_index].count >= ecs->entity_capacity) {
        return DAK_GAME_ECS_CAPACITY_EXCEEDED;
    }
    for (index = 0u; index < ecs->entity_capacity; ++index) {
        DakGameEcsEntitySlot *slot = &ecs->entities[index];
        if (slot->active == 0u && slot->retired == 0u) {
            if (slot->generation == 0u) slot->generation = 1u;
            slot->active = 1u;
            slot->component_mask = 0u;
            slot->archetype_index = empty_archetype_index;
            slot->row_index = ecs->archetypes[empty_archetype_index].count;
            ecs->archetypes[empty_archetype_index].entity_indices[slot->row_index] = index;
            ++ecs->archetypes[empty_archetype_index].count;
            ++ecs->active_entity_count;
            entity_out->index = index;
            entity_out->generation = slot->generation;
            return DAK_GAME_ECS_OK;
        }
    }
    return DAK_GAME_ECS_CAPACITY_EXCEEDED;
}

DakGameEcsStatus dak_game_ecs_entity_destroy(
    DakGameEcs *ecs,
    DakGameEcsEntity entity
) {
    DakGameEcsEntitySlot *slot = resolve_entity(ecs, entity);
    uint32_t component_id;
    if (slot == NULL) return DAK_GAME_ECS_STALE_HANDLE;
    archetype_remove_member(ecs, slot, entity.index);
    for (component_id = 0u; component_id < ecs->component_count; ++component_id) {
        DakGameEcsComponentType *component = &ecs->components[component_id];
        memset(component->storage +
                   (size_t)entity.index * component->component_size,
               0, component->component_size);
    }
    slot->active = 0u;
    slot->component_mask = 0u;
    slot->archetype_index = 0u;
    slot->row_index = 0u;
    if (ecs->active_entity_count > 0u) --ecs->active_entity_count;
    if (slot->generation == UINT32_MAX) {
        slot->retired = 1u;
    } else {
        ++slot->generation;
    }
    return DAK_GAME_ECS_OK;
}

DakGameEcsStatus dak_game_ecs_component_add(
    DakGameEcs *ecs,
    DakGameEcsEntity entity,
    uint32_t component_id
) {
    DakGameEcsEntitySlot *slot = resolve_entity(ecs, entity);
    uint32_t target_index;
    uint32_t new_mask;
    DakGameEcsStatus status;
    if (slot == NULL) return DAK_GAME_ECS_STALE_HANDLE;
    if (component_id >= ecs->component_count ||
        ecs->components[component_id].active != 1u) {
        return DAK_GAME_ECS_COMPONENT_NOT_REGISTERED;
    }
    if (component_id >= 32u) return DAK_GAME_ECS_COMPONENT_NOT_REGISTERED;
    if ((slot->component_mask & (UINT32_C(1) << component_id)) != 0u) {
        return DAK_GAME_ECS_COMPONENT_PRESENT;
    }
    new_mask = slot->component_mask | (UINT32_C(1) << component_id);
    status = get_or_create_archetype(ecs, new_mask, &target_index);
    if (status != DAK_GAME_ECS_OK) return status;
    status = move_entity_to_archetype(ecs, entity, slot, target_index);
    if (status != DAK_GAME_ECS_OK) return status;
    slot->component_mask = new_mask;
    memset(ecs->components[component_id].storage +
               (size_t)entity.index * ecs->components[component_id].component_size,
           0, ecs->components[component_id].component_size);
    return DAK_GAME_ECS_OK;
}

DakGameEcsStatus dak_game_ecs_component_remove(
    DakGameEcs *ecs,
    DakGameEcsEntity entity,
    uint32_t component_id
) {
    DakGameEcsEntitySlot *slot = resolve_entity(ecs, entity);
    uint32_t target_index;
    uint32_t new_mask;
    DakGameEcsStatus status;
    if (slot == NULL) return DAK_GAME_ECS_STALE_HANDLE;
    if (component_id >= ecs->component_count ||
        ecs->components[component_id].active != 1u) {
        return DAK_GAME_ECS_COMPONENT_NOT_REGISTERED;
    }
    if (component_id >= 32u) return DAK_GAME_ECS_COMPONENT_NOT_REGISTERED;
    if ((slot->component_mask & (UINT32_C(1) << component_id)) == 0u) {
        return DAK_GAME_ECS_COMPONENT_MISSING;
    }
    new_mask = slot->component_mask & ~(UINT32_C(1) << component_id);
    status = get_or_create_archetype(ecs, new_mask, &target_index);
    if (status != DAK_GAME_ECS_OK) return status;
    status = move_entity_to_archetype(ecs, entity, slot, target_index);
    if (status != DAK_GAME_ECS_OK) return status;
    slot->component_mask = new_mask;
    memset(ecs->components[component_id].storage +
               (size_t)entity.index * ecs->components[component_id].component_size,
           0, ecs->components[component_id].component_size);
    return DAK_GAME_ECS_OK;
}

DakGameEcsStatus dak_game_ecs_component_write(
    DakGameEcs *ecs,
    DakGameEcsEntity entity,
    uint32_t component_id,
    const void *value,
    size_t value_size
) {
    DakGameEcsEntitySlot *slot = resolve_entity(ecs, entity);
    DakGameEcsComponentType *component;
    if (slot == NULL) return DAK_GAME_ECS_STALE_HANDLE;
    if (value == NULL || component_id >= ecs->component_count ||
        ecs->components[component_id].active != 1u) {
        return DAK_GAME_ECS_INVALID_ARGUMENT;
    }
    component = &ecs->components[component_id];
    if ((slot->component_mask & (UINT32_C(1) << component_id)) == 0u) {
        return DAK_GAME_ECS_COMPONENT_MISSING;
    }
    if (value_size != component->component_size) return DAK_GAME_ECS_INVALID_ARGUMENT;
    memcpy(component->storage + (size_t)entity.index * component->component_size,
           value, component->component_size);
    return DAK_GAME_ECS_OK;
}

DakGameEcsStatus dak_game_ecs_component_read(
    const DakGameEcs *ecs,
    DakGameEcsEntity entity,
    uint32_t component_id,
    void *value_out,
    size_t value_size
) {
    const DakGameEcsEntitySlot *slot = resolve_const_entity(ecs, entity);
    const DakGameEcsComponentType *component;
    if (slot == NULL) return DAK_GAME_ECS_STALE_HANDLE;
    if (value_out == NULL || component_id >= ecs->component_count ||
        ecs->components[component_id].active != 1u) {
        return DAK_GAME_ECS_INVALID_ARGUMENT;
    }
    component = &ecs->components[component_id];
    if ((slot->component_mask & (UINT32_C(1) << component_id)) == 0u) {
        return DAK_GAME_ECS_COMPONENT_MISSING;
    }
    if (value_size != component->component_size) return DAK_GAME_ECS_INVALID_ARGUMENT;
    memcpy(value_out, component->storage + (size_t)entity.index * component->component_size,
           component->component_size);
    return DAK_GAME_ECS_OK;
}

DakGameEcsStatus dak_game_ecs_query(
    const DakGameEcs *ecs,
    uint32_t required_components,
    uint32_t excluded_components,
    DakGameEcsEntity *entities_out,
    size_t entity_capacity,
    size_t *required_count_out
) {
    size_t required = 0u;
    uint32_t index;
    if (!ecs_valid(ecs) || required_count_out == NULL ||
        (entities_out == NULL && entity_capacity != 0u)) {
        return DAK_GAME_ECS_INVALID_ARGUMENT;
    }
    *required_count_out = 0u;
    if (((required_components | excluded_components) & ~registered_mask(ecs)) != 0u ||
        (required_components & excluded_components) != 0u) {
        return DAK_GAME_ECS_INVALID_ARGUMENT;
    }
    for (index = 0u; index < ecs->entity_capacity; ++index) {
        const DakGameEcsEntitySlot *slot = &ecs->entities[index];
        if (slot->active == 1u &&
            (slot->component_mask & required_components) == required_components &&
            (slot->component_mask & excluded_components) == 0u) {
            ++required;
        }
    }
    *required_count_out = required;
    if (entity_capacity < required) return DAK_GAME_ECS_BUFFER_TOO_SMALL;

    required = 0u;
    for (index = 0u; index < ecs->entity_capacity; ++index) {
        const DakGameEcsEntitySlot *slot = &ecs->entities[index];
        if (slot->active == 1u &&
            (slot->component_mask & required_components) == required_components &&
            (slot->component_mask & excluded_components) == 0u) {
            entities_out[required].index = index;
            entities_out[required].generation = slot->generation;
            ++required;
        }
    }
    return DAK_GAME_ECS_OK;
}

size_t dak_game_ecs_archetype_count(const DakGameEcs *ecs) {
    return ecs_valid(ecs) ? (size_t)ecs->active_archetype_count : 0u;
}

const char *dak_game_ecs_status_name(DakGameEcsStatus status) {
    switch (status) {
    case DAK_GAME_ECS_OK: return "ok";
    case DAK_GAME_ECS_INVALID_ARGUMENT: return "invalid ECS argument";
    case DAK_GAME_ECS_CAPACITY_EXCEEDED: return "ECS capacity exceeded";
    case DAK_GAME_ECS_STALE_HANDLE: return "stale ECS entity handle";
    case DAK_GAME_ECS_COMPONENT_NOT_REGISTERED: return "component is not registered";
    case DAK_GAME_ECS_COMPONENT_MISSING: return "entity does not own component";
    case DAK_GAME_ECS_COMPONENT_PRESENT: return "entity already owns component";
    case DAK_GAME_ECS_BUFFER_TOO_SMALL: return "ECS query buffer is too small";
    case DAK_GAME_ECS_ARITHMETIC_OVERFLOW: return "ECS capacity arithmetic overflow";
    default: return "unknown ECS status";
    }
}
