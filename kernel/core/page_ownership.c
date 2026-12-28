#include "page_ownership.h"

static int range_valid(uint64_t total_pages, uint64_t first_page,
                       uint64_t page_count)
{
    return page_count != 0u && first_page < total_pages &&
           page_count <= total_pages - first_page;
}

int dak_page_ownership_range_is_allocated(
    const uint8_t *bitmap, uint64_t total_pages, uint64_t first_page,
    uint64_t page_count)
{
    if (bitmap == 0 || !range_valid(total_pages, first_page, page_count))
        return 0;
    for (uint64_t page = first_page; page < first_page + page_count; ++page) {
        const uint8_t mask = (uint8_t)(1u << (page & 7u));
        if ((bitmap[page >> 3u] & mask) == 0u) return 0;
    }
    return 1;
}

void dak_page_ownership_mark(
    uint8_t *bitmap, uint64_t total_pages, uint64_t first_page,
    uint64_t page_count)
{
    if (bitmap == 0 || !range_valid(total_pages, first_page, page_count))
        return;
    for (uint64_t page = first_page; page < first_page + page_count; ++page)
        bitmap[page >> 3u] |= (uint8_t)(1u << (page & 7u));
}

void dak_page_ownership_clear(
    uint8_t *bitmap, uint64_t total_pages, uint64_t first_page,
    uint64_t page_count)
{
    if (bitmap == 0 || !range_valid(total_pages, first_page, page_count))
        return;
    for (uint64_t page = first_page; page < first_page + page_count; ++page)
        bitmap[page >> 3u] &= (uint8_t)~(uint8_t)(1u << (page & 7u));
}
