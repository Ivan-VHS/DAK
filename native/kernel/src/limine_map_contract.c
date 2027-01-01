#include "limine_map_contract.h"

#include <stddef.h>

duckos_limine_map_status duckos_limine_map_validate(
    const struct limine_memmap_response *map
) {
    uint64_t index;
    uint64_t previous_end = 0u;

    if (map == NULL || map->entries == NULL || map->entry_count == 0u) {
        return DUCKOS_LIMINE_MAP_INVALID_ARGUMENT;
    }
    if (map->entry_count > DUCKOS_LIMINE_MAP_MAX_ENTRIES) {
        return DUCKOS_LIMINE_MAP_TOO_MANY_ENTRIES;
    }
    for (index = 0u; index < map->entry_count; ++index) {
        const struct limine_memmap_entry *entry = map->entries[index];
        uint64_t end;
        if (entry == NULL) return DUCKOS_LIMINE_MAP_NULL_ENTRY;
        if (entry->length == 0u) return DUCKOS_LIMINE_MAP_EMPTY_RANGE;
        if (entry->base > UINT64_MAX - entry->length) return DUCKOS_LIMINE_MAP_RANGE_OVERFLOW;
        if (entry->type > LIMINE_MEMMAP_RESERVED_MAPPED) return DUCKOS_LIMINE_MAP_UNKNOWN_TYPE;
        end = entry->base + entry->length;
        if (index != 0u && entry->base < previous_end) {
            return DUCKOS_LIMINE_MAP_UNSORTED_OR_OVERLAPPING;
        }
        previous_end = end;
    }
    return DUCKOS_LIMINE_MAP_OK;
}
