#ifndef DAK_MOBILE_CAPABILITY_H
#define DAK_MOBILE_CAPABILITY_H

#include <dak/status.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CAP_RIGHT_READ  (UINT32_C(1) << 0)
#define DAK_CAP_RIGHT_WRITE (UINT32_C(1) << 1)
#define DAK_CAP_RIGHT_EXEC  (UINT32_C(1) << 2)
#define DAK_CAP_RIGHT_ADMIN (UINT32_C(1) << 3)

typedef uint32_t dak_cap_handle_t;

typedef struct dak_cap_entry {
    uint32_t generation;
    uint32_t resource_type;
    uint32_t rights;
    uint32_t active;
    uint64_t resource_id;
} dak_cap_entry_t;

/* Fixed table; single-owner mutation, no heap and no implicit authority. */
typedef struct dak_cap_table {
    dak_cap_entry_t *entries;
    size_t capacity;
} dak_cap_table_t;

dak_status_t dak_cap_table_init(dak_cap_table_t *table,
                                dak_cap_entry_t *entries, size_t capacity);
dak_status_t dak_cap_issue(dak_cap_table_t *table, uint32_t resource_type,
                          uint64_t resource_id, uint32_t rights,
                          dak_cap_handle_t *out_handle);
dak_status_t dak_cap_check(const dak_cap_table_t *table, dak_cap_handle_t handle,
                           uint32_t resource_type, uint32_t required_rights,
                           uint64_t *out_resource_id);
dak_status_t dak_cap_revoke(dak_cap_table_t *table, dak_cap_handle_t handle);

#ifdef __cplusplus
}
#endif
#endif
