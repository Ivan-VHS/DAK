#ifndef DAK_USER_PROCESS_H
#define DAK_USER_PROCESS_H

#include <stddef.h>
#include <stdint.h>

#include "frame_allocator.h"
#include "page_table.h"
#include "capability_ledger.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_user_process_status {
    DAK_USER_PROCESS_OK = 0,
    DAK_USER_PROCESS_INVALID_ARGUMENT = -1,
    DAK_USER_PROCESS_BAD_ELF = -2,
    DAK_USER_PROCESS_UNSUPPORTED_IMAGE = -3,
    DAK_USER_PROCESS_OUT_OF_MEMORY = -4,
    DAK_USER_PROCESS_MAPPING_FAILED = -5,
    DAK_USER_PROCESS_ABI_FAILED = -6,
    DAK_USER_PROCESS_ENTRY_RETURNED = -7,
    DAK_USER_PROCESS_CAPABILITY_FAILED = -8,
    DAK_USER_PROCESS_SECURITY_DENIED = -9
} dak_user_process_status;

/*
 * Loads a bounded ELF64 ET_EXEC image into a private address space, creates a
 * guarded-by-absence user stack, installs a DABI64 syscall entry and enters
 * Ring 3. The first process is intentionally single-shot: its SYS_EXIT logs
 * the result and halts the QEMU smoke image instead of returning to boot.
 */
dak_user_process_status dak_user_process_run_smoke(
    const void *elf_image,
    size_t elf_size,
    duckos_page_table_space *kernel_space,
    dakos_frame_allocator *frames,
    uint64_t hhdm_offset,
    dak_capability_ledger *capability_ledger,
    dak_capability_principal kernel_authority
);

#ifdef __cplusplus
}
#endif

#endif
