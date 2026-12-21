#ifndef DAK_MOBILE_ARENA_H
#define DAK_MOBILE_ARENA_H

#include <dak/status.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dak_arena {
    unsigned char *memory;
    size_t capacity;
    size_t used;
} dak_arena_t;

typedef struct dak_arena_mark {
    size_t used;
} dak_arena_mark_t;

/* Caller owns backing memory for the arena's entire lifetime. */
dak_status_t dak_arena_init(dak_arena_t *arena, void *memory, size_t capacity);
dak_status_t dak_arena_alloc(dak_arena_t *arena, size_t size, size_t alignment, void **out);
dak_status_t dak_arena_alloc_zeroed(dak_arena_t *arena, size_t size, size_t alignment, void **out);
dak_arena_mark_t dak_arena_mark(const dak_arena_t *arena);
dak_status_t dak_arena_reset_to(dak_arena_t *arena, dak_arena_mark_t mark, int clear);
void dak_arena_reset(dak_arena_t *arena, int clear);
size_t dak_arena_remaining(const dak_arena_t *arena);

#ifdef __cplusplus
}
#endif
#endif
