#ifndef DAK_VM_X86_64_ADAPTER_H
#define DAK_VM_X86_64_ADAPTER_H

#include "dak_vm.h"
#include "frame_allocator.h"
#include "page_table.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dak_vm_x86_64_memory_context {
    dakos_frame_allocator *frames;
    uint64_t hhdm_offset;
} dak_vm_x86_64_memory_context;

typedef struct dak_vm_x86_64_space_context {
    duckos_page_table_space *page_tables;
    uint8_t nx_enabled;
    uint8_t reserved[7];
} dak_vm_x86_64_space_context;

/* Uses the owned 4 KiB frame allocator and the validated HHDM window. */
dak_vm_status dak_vm_x86_64_memory_ops_init(
    dak_vm_x86_64_memory_context *context,
    dakos_frame_allocator *frames,
    uint64_t hhdm_offset,
    dak_vm_memory_ops *ops
);

/*
 * Adapts VM map/protect/unmap operations to the active x86-64 page-table
 * implementation. NX must be enabled; otherwise this adapter fails closed.
 */
dak_vm_status dak_vm_x86_64_space_ops_init(
    dak_vm_x86_64_space_context *context,
    duckos_page_table_space *page_tables,
    dak_vm_space_ops *ops
);

#ifdef __cplusplus
}
#endif

#endif
