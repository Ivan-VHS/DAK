#include <dak/capability.h>

#include <string.h>

#define DAK_CAP_SLOT_BITS 16u
#define DAK_CAP_SLOT_MASK UINT32_C(0x0000ffff)
#define DAK_CAP_GENERATION_MASK UINT32_C(0x0000ffff)
#define DAK_CAP_MAX_SLOTS 65535u
#define DAK_CAP_ALL_RIGHTS (DAK_CAP_RIGHT_READ | DAK_CAP_RIGHT_WRITE | DAK_CAP_RIGHT_EXEC | DAK_CAP_RIGHT_ADMIN)

static dak_cap_handle_t dak_cap_encode(size_t slot, uint32_t generation)
{
    return ((generation & DAK_CAP_GENERATION_MASK) << DAK_CAP_SLOT_BITS) |
           (uint32_t)(slot + 1u);
}

static dak_status_t dak_cap_decode(dak_cap_handle_t handle, size_t *slot,
                                  uint32_t *generation)
{
    uint32_t encoded_slot = handle & DAK_CAP_SLOT_MASK;
    if (encoded_slot == 0u || slot == NULL || generation == NULL) {
        return DAK_ERR_INVALID;
    }
    *slot = (size_t)(encoded_slot - 1u);
    *generation = (handle >> DAK_CAP_SLOT_BITS) & DAK_CAP_GENERATION_MASK;
    return *generation == 0u ? DAK_ERR_INVALID : DAK_OK;
}

dak_status_t dak_cap_table_init(dak_cap_table_t *table,
                                dak_cap_entry_t *entries, size_t capacity)
{
    if (table == NULL || entries == NULL) {
        return DAK_ERR_NULL;
    }
    if (capacity == 0u || capacity > DAK_CAP_MAX_SLOTS) {
        return DAK_ERR_RANGE;
    }
    table->entries = entries;
    table->capacity = capacity;
    (void)memset(entries, 0, capacity * sizeof(*entries));
    return DAK_OK;
}

dak_status_t dak_cap_issue(dak_cap_table_t *table, uint32_t resource_type,
                          uint64_t resource_id, uint32_t rights,
                          dak_cap_handle_t *out_handle)
{
    size_t i;
    if (table == NULL || out_handle == NULL || table->entries == NULL) {
        return DAK_ERR_NULL;
    }
    *out_handle = 0u;
    if (resource_type == 0u || rights == 0u || (rights & ~DAK_CAP_ALL_RIGHTS) != 0u) {
        return DAK_ERR_INVALID;
    }
    for (i = 0u; i < table->capacity; ++i) {
        dak_cap_entry_t *entry = &table->entries[i];
        if (entry->active == 0u) {
            uint32_t generation = (entry->generation + 1u) & DAK_CAP_GENERATION_MASK;
            if (generation == 0u) {
                generation = 1u;
            }
            entry->generation = generation;
            entry->resource_type = resource_type;
            entry->resource_id = resource_id;
            entry->rights = rights;
            entry->active = 1u;
            *out_handle = dak_cap_encode(i, generation);
            return DAK_OK;
        }
    }
    return DAK_ERR_CAPACITY;
}

dak_status_t dak_cap_check(const dak_cap_table_t *table, dak_cap_handle_t handle,
                           uint32_t resource_type, uint32_t required_rights,
                           uint64_t *out_resource_id)
{
    size_t slot;
    uint32_t generation;
    dak_status_t status;
    const dak_cap_entry_t *entry;

    if (table == NULL || out_resource_id == NULL || table->entries == NULL) {
        return DAK_ERR_NULL;
    }
    *out_resource_id = 0u;
    status = dak_cap_decode(handle, &slot, &generation);
    if (status != DAK_OK || slot >= table->capacity) {
        return DAK_ERR_STALE;
    }
    entry = &table->entries[slot];
    if (entry->active == 0u || entry->generation != generation) {
        return DAK_ERR_STALE;
    }
    if (resource_type != 0u && entry->resource_type != resource_type) {
        return DAK_ERR_PERMISSION;
    }
    if ((entry->rights & required_rights) != required_rights) {
        return DAK_ERR_PERMISSION;
    }
    *out_resource_id = entry->resource_id;
    return DAK_OK;
}

dak_status_t dak_cap_revoke(dak_cap_table_t *table, dak_cap_handle_t handle)
{
    size_t slot;
    uint32_t generation;
    dak_status_t status;
    dak_cap_entry_t *entry;

    if (table == NULL || table->entries == NULL) {
        return DAK_ERR_NULL;
    }
    status = dak_cap_decode(handle, &slot, &generation);
    if (status != DAK_OK || slot >= table->capacity) {
        return DAK_ERR_STALE;
    }
    entry = &table->entries[slot];
    if (entry->active == 0u || entry->generation != generation) {
        return DAK_ERR_STALE;
    }
    entry->active = 0u;
    entry->resource_id = 0u;
    entry->resource_type = 0u;
    entry->rights = 0u;
    return DAK_OK;
}
