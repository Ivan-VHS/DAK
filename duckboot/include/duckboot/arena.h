#ifndef DAKBOOT_ARENA_H
#define DAKBOOT_ARENA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct dakboot_arena {
    uint8_t *base;
    size_t capacity;
    size_t used;
} dakboot_arena;

typedef enum dakboot_arena_status {
    DAKBOOT_ARENA_OK = 0,
    DAKBOOT_ARENA_INVALID_ARGUMENT = -1,
    DAKBOOT_ARENA_INVALID_ALIGNMENT = -2,
    DAKBOOT_ARENA_OUT_OF_MEMORY = -3,
    DAKBOOT_ARENA_INVALID_CHECKPOINT = -4
} dakboot_arena_status;

dakboot_arena_status dakboot_arena_init(
    dakboot_arena *arena,
    void *storage,
    size_t capacity
);

void *dakboot_arena_allocate(
    dakboot_arena *arena,
    size_t size,
    size_t alignment
);

size_t dakboot_arena_checkpoint(const dakboot_arena *arena);

dakboot_arena_status dakboot_arena_rewind(
    dakboot_arena *arena,
    size_t checkpoint,
    bool clear_released_memory
);

void dakboot_arena_reset(dakboot_arena *arena, bool clear_memory);

#endif
