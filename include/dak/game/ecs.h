#ifndef DAK_GAME_ECS_H
#define DAK_GAME_ECS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_ECS_ABI_VERSION 1u
#define DAK_GAME_ECS_MAX_COMPONENTS 32u
#define DAK_GAME_ECS_MAX_ARCHETYPES 64u
#define DAK_GAME_ECS_MAX_ENTITIES 4096u

typedef enum {
    DAK_GAME_ECS_OK = 0,
    DAK_GAME_ECS_INVALID_ARGUMENT = 1,
    DAK_GAME_ECS_CAPACITY_EXCEEDED = 2,
    DAK_GAME_ECS_STALE_HANDLE = 3,
    DAK_GAME_ECS_COMPONENT_NOT_REGISTERED = 4,
    DAK_GAME_ECS_COMPONENT_MISSING = 5,
    DAK_GAME_ECS_COMPONENT_PRESENT = 6,
    DAK_GAME_ECS_BUFFER_TOO_SMALL = 7,
    DAK_GAME_ECS_ARITHMETIC_OVERFLOW = 8
} DakGameEcsStatus;

typedef struct {
    uint32_t index;
    uint32_t generation;
} DakGameEcsEntity;

typedef struct {
    uint32_t component_id;
    uint32_t active;
    size_t component_size;
    size_t component_alignment;
    size_t storage_bytes;
    unsigned char *storage;
} DakGameEcsComponentType;

typedef struct {
    uint32_t active;
    uint32_t component_mask;
    uint32_t count;
    uint32_t *entity_indices;
} DakGameEcsArchetype;

typedef struct {
    uint32_t generation;
    uint32_t active;
    uint32_t retired;
    uint32_t archetype_index;
    uint32_t row_index;
    uint32_t component_mask;
} DakGameEcsEntitySlot;

typedef struct {
    DakGameEcsComponentType *components;
    DakGameEcsEntitySlot *entities;
    DakGameEcsArchetype *archetypes;
    uint32_t *archetype_entity_storage;
    uint32_t component_capacity;
    uint32_t component_count;
    uint32_t entity_capacity;
    uint32_t active_entity_count;
    uint32_t archetype_capacity;
    uint32_t active_archetype_count;
    uint32_t initialized;
    uint32_t reserved;
} DakGameEcs;

/*
 * All metadata and component columns are caller-owned. Each component column
 * contains entity_capacity tightly packed values indexed by entity slot.
 * Components must be trivially copyable byte records; no destructor is called.
 */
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
);

DakGameEcsStatus dak_game_ecs_register_component(
    DakGameEcs *ecs,
    size_t component_size,
    size_t component_alignment,
    void *component_storage,
    size_t component_storage_bytes,
    uint32_t *component_id_out
);

DakGameEcsStatus dak_game_ecs_entity_create(
    DakGameEcs *ecs,
    DakGameEcsEntity *entity_out
);
DakGameEcsStatus dak_game_ecs_entity_destroy(
    DakGameEcs *ecs,
    DakGameEcsEntity entity
);
DakGameEcsStatus dak_game_ecs_component_add(
    DakGameEcs *ecs,
    DakGameEcsEntity entity,
    uint32_t component_id
);
DakGameEcsStatus dak_game_ecs_component_remove(
    DakGameEcs *ecs,
    DakGameEcsEntity entity,
    uint32_t component_id
);
DakGameEcsStatus dak_game_ecs_component_write(
    DakGameEcs *ecs,
    DakGameEcsEntity entity,
    uint32_t component_id,
    const void *value,
    size_t value_size
);
DakGameEcsStatus dak_game_ecs_component_read(
    const DakGameEcs *ecs,
    DakGameEcsEntity entity,
    uint32_t component_id,
    void *value_out,
    size_t value_size
);

/*
 * Queries return live entities in ascending entity-slot order. The operation
 * counts matches first and leaves output untouched when capacity is too small.
 * A query with zero masks matches every live entity.
 */
DakGameEcsStatus dak_game_ecs_query(
    const DakGameEcs *ecs,
    uint32_t required_components,
    uint32_t excluded_components,
    DakGameEcsEntity *entities_out,
    size_t entity_capacity,
    size_t *required_count_out
);

size_t dak_game_ecs_archetype_count(const DakGameEcs *ecs);
const char *dak_game_ecs_status_name(DakGameEcsStatus status);

#ifdef __cplusplus
}
#endif

#endif
