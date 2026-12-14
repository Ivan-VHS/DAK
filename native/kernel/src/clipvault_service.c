#include "clipvault_api.h"

static dak_clipvault_store kernel_clipvault;
static uint8_t clipvault_ready;

void duckos_kernel_clipvault_init(void)
{
    dak_clipvault_init(&kernel_clipvault);
    clipvault_ready = 1u;
}

uint32_t duckos_kernel_clipvault_count(void)
{
    return clipvault_ready != 0u ? dak_clipvault_count(&kernel_clipvault) : 0u;
}

dak_clipvault_status duckos_kernel_clipvault_add(
    const char *title, uint32_t title_length, const char *text,
    uint32_t text_length, uint64_t created_at_ms, uint64_t *id_out)
{
    if (clipvault_ready == 0u) return DAK_CLIPVAULT_INVALID_ARGUMENT;
    return dak_clipvault_add(&kernel_clipvault, title, title_length, text,
        text_length, created_at_ms, 1u, 0u, id_out);
}

dak_clipvault_status duckos_kernel_clipvault_get(
    uint32_t index, dak_clipvault_entry *entry_out)
{
    if (clipvault_ready == 0u) return DAK_CLIPVAULT_INVALID_ARGUMENT;
    return dak_clipvault_get_at(&kernel_clipvault, index, entry_out);
}

dak_clipvault_status duckos_kernel_clipvault_remove(uint64_t id)
{
    if (clipvault_ready == 0u) return DAK_CLIPVAULT_INVALID_ARGUMENT;
    return dak_clipvault_remove(&kernel_clipvault, id);
}
