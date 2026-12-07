#include "dak/anthem_runtime.h"

#include <limits.h>

static bool pmm_valid(const dak_anthem_pmm *pmm) {
    return pmm != NULL && pmm->used_pages <= pmm->total_pages &&
           pmm->free_pages == pmm->total_pages - pmm->used_pages;
}

dak_anthem_status dak_anthem_pmm_init(dak_anthem_pmm *pmm, uint64_t pages) {
    if (pmm == NULL || pages == 0u) return DAK_ANTHEM_EINVAL;
    pmm->total_pages = pages;
    pmm->used_pages = 0u;
    pmm->free_pages = pages;
    return DAK_ANTHEM_OK;
}

dak_anthem_status dak_anthem_pmm_reserve(dak_anthem_pmm *pmm, uint64_t pages) {
    if (!pmm_valid(pmm)) return DAK_ANTHEM_ESTATE;
    if (pages == 0u) return DAK_ANTHEM_EINVAL;
    if (pages > pmm->free_pages) return DAK_ANTHEM_ENOMEM;
    pmm->used_pages += pages; /* safe: pages <= total - used */
    pmm->free_pages -= pages;
    return DAK_ANTHEM_OK;
}

dak_anthem_status dak_anthem_pmm_release(dak_anthem_pmm *pmm, uint64_t pages) {
    if (!pmm_valid(pmm)) return DAK_ANTHEM_ESTATE;
    if (pages == 0u || pages > pmm->used_pages) return DAK_ANTHEM_EINVAL;
    pmm->used_pages -= pages;
    pmm->free_pages += pages; /* bounded by total_pages */
    return DAK_ANTHEM_OK;
}

dak_anthem_status dak_anthem_arena_init(dak_anthem_arena *arena,
                                         uintptr_t base, size_t capacity) {
    if (arena == NULL || capacity == 0u || base > UINTPTR_MAX - capacity)
        return DAK_ANTHEM_EINVAL;
    arena->base = base;
    arena->capacity = capacity;
    arena->offset = 0u;
    arena->allocations = 0u;
    return DAK_ANTHEM_OK;
}

dak_anthem_status dak_anthem_arena_alloc(dak_anthem_arena *arena,
                                          size_t size, size_t alignment,
                                          uintptr_t *out) {
    size_t rem, padding, aligned;
    if (arena == NULL || out == NULL || size == 0u || alignment == 0u)
        return DAK_ANTHEM_EINVAL;
    *out = (uintptr_t)0;
    if (arena->offset > arena->capacity) return DAK_ANTHEM_ESTATE;
    rem = arena->offset % alignment;
    padding = rem == 0u ? 0u : alignment - rem;
    if (padding > arena->capacity - arena->offset) return DAK_ANTHEM_ENOMEM;
    aligned = arena->offset + padding;
    if (size > arena->capacity - aligned) return DAK_ANTHEM_ENOMEM;
    if (arena->base > UINTPTR_MAX - aligned) return DAK_ANTHEM_EBOUNDS;
    *out = arena->base + aligned;
    arena->offset = aligned + size;
    if (arena->allocations == SIZE_MAX) return DAK_ANTHEM_ELIMIT;
    arena->allocations++;
    return DAK_ANTHEM_OK;
}

void dak_anthem_arena_reset(dak_anthem_arena *arena) {
    if (arena == NULL) return;
    arena->offset = 0u;
    arena->allocations = 0u;
}

dak_anthem_status dak_anthem_queue_push(dak_anthem_event_queue *queue,
                                         const dak_anthem_event *event) {
    size_t tail;
    if (queue == NULL || event == NULL) return DAK_ANTHEM_EINVAL;
    if (queue->head >= DAK_ANTHEM_MAX_QUEUE ||
        queue->count > DAK_ANTHEM_MAX_QUEUE) return DAK_ANTHEM_ESTATE;
    if (queue->count == DAK_ANTHEM_MAX_QUEUE) return DAK_ANTHEM_ELIMIT;
    tail = (queue->head + queue->count) % DAK_ANTHEM_MAX_QUEUE;
    queue->entries[tail] = *event;
    queue->count++;
    return DAK_ANTHEM_OK;
}

dak_anthem_status dak_anthem_queue_pop(dak_anthem_event_queue *queue,
                                        dak_anthem_event *out) {
    if (queue == NULL || out == NULL) return DAK_ANTHEM_EINVAL;
    if (queue->head >= DAK_ANTHEM_MAX_QUEUE ||
        queue->count > DAK_ANTHEM_MAX_QUEUE) return DAK_ANTHEM_ESTATE;
    if (queue->count == 0u) return DAK_ANTHEM_EBOUNDS;
    *out = queue->entries[queue->head];
    queue->head = (queue->head + 1u) % DAK_ANTHEM_MAX_QUEUE;
    queue->count--;
    return DAK_ANTHEM_OK;
}

bool dak_anthem_rect_intersect(const dak_anthem_rect *a,
                                const dak_anthem_rect *b,
                                dak_anthem_rect *out) {
    int64_t left, top, right_a, right_b, bottom_a, bottom_b, right, bottom;
    if (a == NULL || b == NULL || out == NULL) return false;
    if (a->width == 0u || a->height == 0u ||
        b->width == 0u || b->height == 0u) return false;
    left = a->x > b->x ? a->x : b->x;
    top = a->y > b->y ? a->y : b->y;
    right_a = (int64_t)a->x + a->width;
    right_b = (int64_t)b->x + b->width;
    bottom_a = (int64_t)a->y + a->height;
    bottom_b = (int64_t)b->y + b->height;
    right = right_a < right_b ? right_a : right_b;
    bottom = bottom_a < bottom_b ? bottom_a : bottom_b;
    if (right <= left || bottom <= top ||
        right - left > UINT32_MAX || bottom - top > UINT32_MAX) return false;
    out->x = (int32_t)left;
    out->y = (int32_t)top;
    out->width = (uint32_t)(right - left);
    out->height = (uint32_t)(bottom - top);
    return true;
}

bool dak_anthem_cap_has(uint32_t granted, uint32_t requested) {
    if (requested == 0u || (requested & (requested - 1u)) != 0u) return false;
    return (granted & requested) == requested;
}

uint32_t dak_anthem_frame_budget(uint32_t hz) {
    if (hz == 120u) return DAK_ANTHEM_FRAME_120_US;
    if (hz == 60u) return DAK_ANTHEM_FRAME_60_US;
    return 0u; /* unsupported mode: caller must fail closed */
}
