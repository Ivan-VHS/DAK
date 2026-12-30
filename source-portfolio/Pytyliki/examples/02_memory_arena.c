/*
 * Purpose: demonstrate bounded arena allocation, alignment, mark and rewind.
 * Build/run: cmake --build build --target pytyliki-example-memory-arena
 * Expected marker: PYTYLIKI_EXAMPLE_MEMORY_ARENA:PASS
 */
#include <pytyliki/memory.h>

#include <stdio.h>
#include <string.h>

int main(void) {
    unsigned char storage[128];
    pl_arena_t arena;
    pl_arena_mark_t checkpoint;
    pl_arena_stats_t stats;
    unsigned char *persistent;
    unsigned char *temporary;

    if (pl_arena_init(&arena, storage, sizeof(storage)) != PL_STATUS_OK) {
        fputs("arena initialization failed\n", stderr);
        return 1;
    }

    persistent = (unsigned char *)pl_arena_alloc(&arena, 24u, 8u);
    if (persistent == NULL || !pl_memory_is_aligned(persistent, 8u)) {
        fputs("persistent allocation failed or is misaligned\n", stderr);
        return 1;
    }
    memset(persistent, 0x5Au, 24u);

    if (pl_arena_mark(&arena, &checkpoint) != PL_STATUS_OK) {
        fputs("arena checkpoint failed\n", stderr);
        return 1;
    }

    temporary = (unsigned char *)pl_arena_alloc(&arena, 32u, 16u);
    if (temporary == NULL || !pl_memory_is_aligned(temporary, 16u)) {
        fputs("temporary allocation failed or is misaligned\n", stderr);
        return 1;
    }
    memset(temporary, 0xA5u, 32u);

    if (pl_arena_rewind(&arena, checkpoint, 1) != PL_STATUS_OK ||
        pl_arena_get_stats(&arena, &stats) != PL_STATUS_OK) {
        fputs("arena rewind or statistics failed\n", stderr);
        return 1;
    }

    if (stats.used != checkpoint.used || stats.peak_used < stats.used ||
        persistent[0] != 0x5Au) {
        fputs("arena rewind violated the checkpoint invariant\n", stderr);
        return 1;
    }

    printf("arena_used=%zu arena_peak=%zu\n", stats.used, stats.peak_used);
    puts("PYTYLIKI_EXAMPLE_MEMORY_ARENA:PASS");
    pl_arena_destroy(&arena);
    return 0;
}
