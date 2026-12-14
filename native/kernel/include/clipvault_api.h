#ifndef DAK_KERNEL_CLIPVAULT_API_H
#define DAK_KERNEL_CLIPVAULT_API_H
#include "clipvault.h"
/*
 * Kernel-internal entry points only. Do not expose them as syscalls until
 * user-mode caller validation, capabilities and SMP synchronization exist.
 */
void duckos_kernel_clipvault_init(void);
uint32_t duckos_kernel_clipvault_count(void);
dak_clipvault_status duckos_kernel_clipvault_add(
    const char *title, uint32_t title_length, const char *text,
    uint32_t text_length, uint64_t created_at_ms, uint64_t *id_out);
dak_clipvault_status duckos_kernel_clipvault_get(
    uint32_t index, dak_clipvault_entry *entry_out);
dak_clipvault_status duckos_kernel_clipvault_remove(uint64_t id);
#endif
