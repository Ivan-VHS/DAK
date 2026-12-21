#include <dak/arena.h>

#include <string.h>
#include <stdint.h>

static int dak_is_power_of_two(size_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

dak_status_t dak_arena_init(dak_arena_t *arena, void *memory, size_t capacity)
{
    if (arena == NULL || (memory == NULL && capacity != 0u)) {
        return DAK_ERR_NULL;
    }
    arena->memory = (unsigned char *)memory;
    arena->capacity = capacity;
    arena->used = 0u;
    return DAK_OK;
}

dak_status_t dak_arena_alloc(dak_arena_t *arena, size_t size, size_t alignment, void **out)
{
    uintptr_t base;
    uintptr_t current;
    uintptr_t aligned;
    size_t offset;
    size_t padding;

    if (arena == NULL || out == NULL) {
        return DAK_ERR_NULL;
    }
    *out = NULL;
    if (alignment == 0u || !dak_is_power_of_two(alignment)) {
        return DAK_ERR_INVALID;
    }
    if (size == 0u) {
        return DAK_ERR_INVALID;
    }
    if (arena->memory == NULL && arena->capacity != 0u) {
        return DAK_ERR_STATE;
    }
    if (arena->used > arena->capacity) {
        return DAK_ERR_STATE;
    }
    if (arena->memory == NULL) {
        return DAK_ERR_CAPACITY;
    }

    base = (uintptr_t)arena->memory;
    if (arena->used > (size_t)(UINTPTR_MAX - base)) {
        return DAK_ERR_RANGE;
    }
    current = base + (uintptr_t)arena->used;
    if (current > UINTPTR_MAX - (uintptr_t)(alignment - 1u)) {
        return DAK_ERR_RANGE;
    }
    aligned = (current + (uintptr_t)(alignment - 1u)) &
              ~((uintptr_t)alignment - (uintptr_t)1u);
    padding = (size_t)(aligned - current);
    if (padding > arena->capacity - arena->used) {
        return DAK_ERR_CAPACITY;
    }
    offset = arena->used + padding;
    if (size > arena->capacity - offset) {
        return DAK_ERR_CAPACITY;
    }

    *out = arena->memory + offset;
    arena->used = offset + size;
    return DAK_OK;
}

dak_status_t dak_arena_alloc_zeroed(dak_arena_t *arena, size_t size, size_t alignment, void **out)
{
    dak_status_t status = dak_arena_alloc(arena, size, alignment, out);
    if (status == DAK_OK) {
        (void)memset(*out, 0, size);
    }
    return status;
}

dak_arena_mark_t dak_arena_mark(const dak_arena_t *arena)
{
    dak_arena_mark_t mark = {0u};
    if (arena != NULL) {
        mark.used = arena->used;
    }
    return mark;
}

dak_status_t dak_arena_reset_to(dak_arena_t *arena, dak_arena_mark_t mark, int clear)
{
    if (arena == NULL) {
        return DAK_ERR_NULL;
    }
    if (mark.used > arena->used || arena->used > arena->capacity) {
        return DAK_ERR_RANGE;
    }
    if (clear != 0 && arena->memory != NULL) {
        (void)memset(arena->memory + mark.used, 0, arena->used - mark.used);
    }
    arena->used = mark.used;
    return DAK_OK;
}

void dak_arena_reset(dak_arena_t *arena, int clear)
{
    if (arena == NULL || arena->used > arena->capacity) {
        return;
    }
    if (clear != 0 && arena->memory != NULL) {
        (void)memset(arena->memory, 0, arena->used);
    }
    arena->used = 0u;
}

size_t dak_arena_remaining(const dak_arena_t *arena)
{
    if (arena == NULL || arena->used > arena->capacity) {
        return 0u;
    }
    return arena->capacity - arena->used;
}
