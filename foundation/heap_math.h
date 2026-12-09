#ifndef DAK_HEAP_MATH_H
#define DAK_HEAP_MATH_H

#include <stdint.h>

/*
 * Compute ceil(bytes / page_size) without an overflow-prone round-up add.
 * The output is left untouched when the request is invalid or exceeds
 * max_pages.
 */
static inline int dakos_heap_pages_for_bytes(
    uint64_t bytes,
    uint64_t page_size,
    uint64_t max_pages,
    uint64_t *page_count
) {
    uint64_t pages;

    if (page_count == 0 || bytes == 0u || page_size == 0u || max_pages == 0u) {
        return 0;
    }

    pages = bytes / page_size;
    if (bytes % page_size != 0u) {
        ++pages;
    }
    if (pages == 0u || pages > max_pages) {
        return 0;
    }

    *page_count = pages;
    return 1;
}

#endif
