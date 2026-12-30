#include "limine_memory.h"
#include "duckos/kernel.h"
#include "duckos/arch_x86_64.h"

#include <stdint.h>

#define DUCKOS_FRAME_COUNT (DUCKOS_MAX_PHYSICAL_ADDRESS / DUCKOS_PAGE_SIZE)
#define DUCKOS_BITMAP_BYTES (DUCKOS_FRAME_COUNT / 8u)
#define DUCKOS_LOW_RESERVED_BYTES UINT64_C(0x01000000)

static uint8_t managed_bitmap[DUCKOS_BITMAP_BYTES];
static uint8_t free_bitmap[DUCKOS_BITMAP_BYTES];
static DuckOsMemoryStats memory_stats;
static uint64_t memory_hhdm_offset;
static uint32_t memory_ready;

static int bit_test(const uint8_t *bitmap, uint64_t index) {
    return (bitmap[index >> 3u] & (uint8_t)(1u << (index & 7u))) != 0u;
}
static void bit_set(uint8_t *bitmap, uint64_t index) {
    bitmap[index >> 3u] |= (uint8_t)(1u << (index & 7u));
}
static void bit_clear(uint8_t *bitmap, uint64_t index) {
    bitmap[index >> 3u] &= (uint8_t)~(uint8_t)(1u << (index & 7u));
}

int duckos_memory_init_limine(const struct limine_memmap_response *map,
                              uint64_t hhdm_offset) {
    uint64_t index;
    if (map == NULL || map->entries == NULL || map->entry_count == 0u ||
        hhdm_offset == 0u ||
        duckos_limine_map_validate(map) != DUCKOS_LIMINE_MAP_OK) return 0;
    for (index = 0u; index < DUCKOS_BITMAP_BYTES; ++index) {
        managed_bitmap[index] = 0u;
        free_bitmap[index] = 0u;
    }
    memory_stats.free_pages = 0u;
    memory_stats.total_pages = 0u;
    memory_stats.used_pages = 0u;
    memory_hhdm_offset = hhdm_offset;
    memory_ready = 0u;

    for (index = 0u; index < map->entry_count; ++index) {
        const struct limine_memmap_entry *entry = map->entries[index];
        uint64_t begin, end, page;
        if (entry == NULL || entry->type != LIMINE_MEMMAP_USABLE ||
            entry->length == 0u || entry->base >= DUCKOS_MAX_PHYSICAL_ADDRESS ||
            entry->base > UINT64_MAX - entry->length) continue;
        begin = (entry->base + DUCKOS_PAGE_SIZE - 1u) &
                ~(DUCKOS_PAGE_SIZE - 1u);
        end = entry->base + entry->length;
        if (end > DUCKOS_MAX_PHYSICAL_ADDRESS) end = DUCKOS_MAX_PHYSICAL_ADDRESS;
        end &= ~(DUCKOS_PAGE_SIZE - 1u);
        if (end <= begin) continue;
        for (page = begin / DUCKOS_PAGE_SIZE;
             page < end / DUCKOS_PAGE_SIZE; ++page) {
            if (!bit_test(managed_bitmap, page)) {
                bit_set(managed_bitmap, page);
                bit_set(free_bitmap, page);
                ++memory_stats.total_pages;
                ++memory_stats.free_pages;
            }
        }
    }

    /* Low firmware and legacy I/O memory is never returned to kernel callers. */
    for (index = 0u; index < DUCKOS_LOW_RESERVED_BYTES / DUCKOS_PAGE_SIZE; ++index) {
        if (bit_test(free_bitmap, index)) {
            bit_clear(free_bitmap, index);
            --memory_stats.free_pages;
        }
    }
    memory_stats.used_pages = memory_stats.total_pages - memory_stats.free_pages;
    memory_ready = memory_stats.free_pages != 0u ? 1u : 0u;
    return memory_ready != 0u;
}

void *duckos_alloc_pages(uint64_t count) {
    uint64_t page, run_start = 0u, run_length = 0u, index;
    uint64_t irq_flags, physical;
    uintptr_t virtual_address;
    volatile uint8_t *bytes;
    if (memory_ready == 0u || count == 0u || count > DUCKOS_FRAME_COUNT) return NULL;
    irq_flags = duckos_irq_save();
    for (page = DUCKOS_LOW_RESERVED_BYTES / DUCKOS_PAGE_SIZE;
         page < DUCKOS_FRAME_COUNT; ++page) {
        if (!bit_test(free_bitmap, page)) {
            run_length = 0u;
            continue;
        }
        if (run_length == 0u) run_start = page;
        ++run_length;
        if (run_length != count) continue;
        physical = run_start * DUCKOS_PAGE_SIZE;
        if (memory_hhdm_offset > (uint64_t)UINTPTR_MAX - physical) {
            duckos_irq_restore(irq_flags);
            return NULL;
        }
        for (index = 0u; index < count; ++index)
            bit_clear(free_bitmap, run_start + index);
        memory_stats.free_pages -= count;
        memory_stats.used_pages += count;
        virtual_address = (uintptr_t)(memory_hhdm_offset + physical);
        duckos_irq_restore(irq_flags);
        bytes = (volatile uint8_t *)virtual_address;
        for (index = 0u; index < count * DUCKOS_PAGE_SIZE; ++index) bytes[index] = 0u;
        return (void *)virtual_address;
    }
    duckos_irq_restore(irq_flags);
    return NULL;
}

void duckos_free_pages(void *address, uint64_t count) {
    uint64_t virtual_address = (uint64_t)(uintptr_t)address;
    uint64_t physical, first, index, irq_flags;
    if (memory_ready == 0u || address == NULL || count == 0u ||
        virtual_address < memory_hhdm_offset) return;
    physical = virtual_address - memory_hhdm_offset;
    if ((physical & (DUCKOS_PAGE_SIZE - 1u)) != 0u ||
        physical < DUCKOS_LOW_RESERVED_BYTES ||
        physical >= DUCKOS_MAX_PHYSICAL_ADDRESS ||
        count > (DUCKOS_MAX_PHYSICAL_ADDRESS - physical) / DUCKOS_PAGE_SIZE) return;
    first = physical / DUCKOS_PAGE_SIZE;
    irq_flags = duckos_irq_save();
    for (index = 0u; index < count; ++index) {
        uint64_t page = first + index;
        if (bit_test(managed_bitmap, page) && !bit_test(free_bitmap, page)) {
            bit_set(free_bitmap, page);
            ++memory_stats.free_pages;
            --memory_stats.used_pages;
        }
    }
    duckos_irq_restore(irq_flags);
}
void *duckos_alloc_page(void) { return duckos_alloc_pages(1u); }
void duckos_free_page(void *address) { duckos_free_pages(address, 1u); }
DuckOsMemoryStats duckos_memory_stats(void) { return memory_stats; }
