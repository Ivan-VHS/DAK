#ifndef DAK_ANTHEM_RUNTIME_H
#define DAK_ANTHEM_RUNTIME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DAK_ANTHEM_PAGE_SIZE 4096u
#define DAK_ANTHEM_MAX_QUEUE 64u
#define DAK_ANTHEM_MAX_LAYERS 32u
#define DAK_ANTHEM_FRAME_60_US 16666u
#define DAK_ANTHEM_FRAME_120_US 8333u

typedef enum {
    DAK_ANTHEM_OK = 0,
    DAK_ANTHEM_EINVAL,
    DAK_ANTHEM_EBOUNDS,
    DAK_ANTHEM_ELIMIT,
    DAK_ANTHEM_ENOMEM,
    DAK_ANTHEM_EIO,
    DAK_ANTHEM_EDENIED,
    DAK_ANTHEM_ESTATE
} dak_anthem_status;

typedef struct {
    uint64_t total_pages;
    uint64_t used_pages;
    uint64_t free_pages;
} dak_anthem_pmm;

typedef struct {
    uintptr_t base;
    size_t capacity;
    size_t offset;
    size_t allocations;
} dak_anthem_arena;

typedef struct {
    uint32_t type;
    uint32_t sender;
    uint64_t sequence;
    uint32_t payload_size;
} dak_anthem_event;

typedef struct {
    dak_anthem_event entries[DAK_ANTHEM_MAX_QUEUE];
    size_t head;
    size_t count;
} dak_anthem_event_queue;

typedef struct {
    int32_t x, y;
    uint32_t width, height;
} dak_anthem_rect;

dak_anthem_status dak_anthem_pmm_init(dak_anthem_pmm *pmm, uint64_t pages);
dak_anthem_status dak_anthem_pmm_reserve(dak_anthem_pmm *pmm, uint64_t pages);
dak_anthem_status dak_anthem_pmm_release(dak_anthem_pmm *pmm, uint64_t pages);
dak_anthem_status dak_anthem_arena_init(dak_anthem_arena *arena, uintptr_t base, size_t capacity);
dak_anthem_status dak_anthem_arena_alloc(dak_anthem_arena *arena, size_t size, size_t alignment, uintptr_t *out);
void dak_anthem_arena_reset(dak_anthem_arena *arena);
dak_anthem_status dak_anthem_queue_push(dak_anthem_event_queue *queue, const dak_anthem_event *event);
dak_anthem_status dak_anthem_queue_pop(dak_anthem_event_queue *queue, dak_anthem_event *out);
bool dak_anthem_rect_intersect(const dak_anthem_rect *a, const dak_anthem_rect *b, dak_anthem_rect *out);
bool dak_anthem_cap_has(uint32_t granted, uint32_t requested);
uint32_t dak_anthem_frame_budget(uint32_t hz);

#endif
