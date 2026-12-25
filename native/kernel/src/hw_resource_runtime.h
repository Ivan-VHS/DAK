#ifndef DUCK_NATIVE_HW_RESOURCE_RUNTIME_H
#define DUCK_NATIVE_HW_RESOURCE_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#include "../../../foundation/page_table.h"
#include "../../../kernel/drivers/hw_resources.h"

#define DUCK_NATIVE_MMIO_WINDOW_SIZE (16u * 1024u * 1024u)

typedef enum duck_native_hw_resource_init_status {
    DUCK_NATIVE_HW_RESOURCES_OK = 0,
    DUCK_NATIVE_HW_RESOURCES_INVALID_ARGUMENT = -1,
    DUCK_NATIVE_HW_RESOURCES_NO_VIRTUAL_WINDOW = -2,
    DUCK_NATIVE_HW_RESOURCES_PAGE_TABLE_UNAVAILABLE = -3
} duck_native_hw_resource_init_status;

typedef struct duck_native_mmio_window {
    uint64_t physical;
    size_t length;
    void *virtual_address;
    uint8_t active;
} duck_native_mmio_window;

typedef struct duck_native_hw_resource_runtime {
    uint64_t hhdm_offset;
    uint64_t mmio_virtual_base;
    uint8_t physical_address_bits;
    uint8_t supports_nx;
    uint8_t page_tables_ready;
    uint8_t mmio_ready;
    duckos_page_table_space page_tables;
    dak_mmio_manager mmio;
    dak_dma_manager dma;
    dak_irq_manager irq;
    duck_native_mmio_window windows[DAK_MMIO_MAX_MAPPINGS];
} duck_native_hw_resource_runtime;

/*
 * Build a view over the currently active kernel page tables. MMIO mappings
 * use a dedicated free PML4 slot and UC (PCD+PWT) cache attributes.
 * DMA and IRQ remain fail-closed until a platform IOMMU/APIC backend is wired.
 */
duck_native_hw_resource_init_status duck_native_hw_resources_init(
    duck_native_hw_resource_runtime *runtime,
    uint64_t hhdm_offset
);

#endif
