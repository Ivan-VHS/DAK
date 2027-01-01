#ifndef DUCKOS_LIMINE_MAP_CONTRACT_H
#define DUCKOS_LIMINE_MAP_CONTRACT_H

#include <stdint.h>
#include "../../../include/duck/limine_abi.h"

#define DUCKOS_LIMINE_MAP_MAX_ENTRIES 256u

typedef enum duckos_limine_map_status {
    DUCKOS_LIMINE_MAP_OK = 0,
    DUCKOS_LIMINE_MAP_INVALID_ARGUMENT = 1,
    DUCKOS_LIMINE_MAP_TOO_MANY_ENTRIES = 2,
    DUCKOS_LIMINE_MAP_NULL_ENTRY = 3,
    DUCKOS_LIMINE_MAP_EMPTY_RANGE = 4,
    DUCKOS_LIMINE_MAP_RANGE_OVERFLOW = 5,
    DUCKOS_LIMINE_MAP_UNKNOWN_TYPE = 6,
    DUCKOS_LIMINE_MAP_UNSORTED_OR_OVERLAPPING = 7
} duckos_limine_map_status;

duckos_limine_map_status duckos_limine_map_validate(
    const struct limine_memmap_response *map
);

#endif
