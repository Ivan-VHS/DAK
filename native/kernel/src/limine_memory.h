#ifndef DUCKOS_LIMINE_MEMORY_H
#define DUCKOS_LIMINE_MEMORY_H
#include <stdint.h>
#include "../../../include/duck/limine_abi.h"
int duckos_memory_init_limine(const struct limine_memmap_response *map,
                              uint64_t hhdm_offset);
#endif
