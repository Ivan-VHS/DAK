#ifndef DAK_KERNEL_PAGE_OWNERSHIP_H
#define DAK_KERNEL_PAGE_OWNERSHIP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A separate bitmap records allocator-owned pages, distinct from pages merely
 * marked occupied because they belong to firmware, the kernel, or boot data. */
int dak_page_ownership_range_is_allocated(
    const uint8_t *bitmap, uint64_t total_pages, uint64_t first_page,
    uint64_t page_count);
void dak_page_ownership_mark(
    uint8_t *bitmap, uint64_t total_pages, uint64_t first_page,
    uint64_t page_count);
void dak_page_ownership_clear(
    uint8_t *bitmap, uint64_t total_pages, uint64_t first_page,
    uint64_t page_count);

#ifdef __cplusplus
}
#endif
#endif
