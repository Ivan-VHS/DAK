#include "limine_map_contract.h"
#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_valid_map(void)
{
    struct limine_memmap_entry a = {0x00000000u, 0x00100000u, LIMINE_MEMMAP_USABLE};
    struct limine_memmap_entry b = {0x00100000u, 0x00200000u, LIMINE_MEMMAP_RESERVED};
    struct limine_memmap_entry c = {0x00300000u, 0x00001000u, LIMINE_MEMMAP_FRAMEBUFFER};
    struct limine_memmap_entry *entries[] = {&a, &b, &c};
    struct limine_memmap_response map = {0u, 3u, entries};
    CHECK(duckos_limine_map_validate(&map) == DUCKOS_LIMINE_MAP_OK);
    return 1;
}

static int test_invalid_header_and_count(void)
{
    struct limine_memmap_entry entry = {0x1000u, 0x1000u, LIMINE_MEMMAP_USABLE};
    struct limine_memmap_entry *entries[] = {&entry};
    struct limine_memmap_response map = {0u, 1u, entries};
    CHECK(duckos_limine_map_validate(NULL) == DUCKOS_LIMINE_MAP_INVALID_ARGUMENT);
    map.entries = NULL;
    CHECK(duckos_limine_map_validate(&map) == DUCKOS_LIMINE_MAP_INVALID_ARGUMENT);
    map.entries = entries;
    map.entry_count = 0u;
    CHECK(duckos_limine_map_validate(&map) == DUCKOS_LIMINE_MAP_INVALID_ARGUMENT);
    map.entry_count = (uint64_t)DUCKOS_LIMINE_MAP_MAX_ENTRIES + 1u;
    CHECK(duckos_limine_map_validate(&map) == DUCKOS_LIMINE_MAP_TOO_MANY_ENTRIES);
    return 1;
}

static int test_invalid_entries(void)
{
    struct limine_memmap_entry empty = {0x1000u, 0u, LIMINE_MEMMAP_USABLE};
    struct limine_memmap_entry overflow = {UINT64_MAX - 7u, 8u, LIMINE_MEMMAP_RESERVED};
    struct limine_memmap_entry unknown = {0x1000u, 0x1000u, 9u};
    struct limine_memmap_entry *entries[] = {NULL};
    struct limine_memmap_response map = {0u, 1u, entries};
    CHECK(duckos_limine_map_validate(&map) == DUCKOS_LIMINE_MAP_NULL_ENTRY);
    entries[0] = &empty;
    CHECK(duckos_limine_map_validate(&map) == DUCKOS_LIMINE_MAP_EMPTY_RANGE);
    entries[0] = &overflow;
    CHECK(duckos_limine_map_validate(&map) == DUCKOS_LIMINE_MAP_RANGE_OVERFLOW);
    entries[0] = &unknown;
    CHECK(duckos_limine_map_validate(&map) == DUCKOS_LIMINE_MAP_UNKNOWN_TYPE);
    return 1;
}

static int test_unsorted_and_overlapping_ranges(void)
{
    struct limine_memmap_entry a = {0x2000u, 0x2000u, LIMINE_MEMMAP_USABLE};
    struct limine_memmap_entry b = {0x1000u, 0x1000u, LIMINE_MEMMAP_RESERVED};
    struct limine_memmap_entry *entries[] = {&a, &b};
    struct limine_memmap_response map = {0u, 2u, entries};
    CHECK(duckos_limine_map_validate(&map) == DUCKOS_LIMINE_MAP_UNSORTED_OR_OVERLAPPING);
    a.base = 0x1000u;
    a.length = 0x2000u;
    b.base = 0x2000u;
    b.length = 0x1000u;
    CHECK(duckos_limine_map_validate(&map) == DUCKOS_LIMINE_MAP_UNSORTED_OR_OVERLAPPING);
    return 1;
}

int main(void)
{
    if (!test_valid_map() || !test_invalid_header_and_count() ||
        !test_invalid_entries() || !test_unsorted_and_overlapping_ranges()) return 1;
    puts("DAK Limine memory-map contract tests passed");
    return 0;
}
