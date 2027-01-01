#ifndef PYTYLIKI_LINEAR_RESOURCE_H
#define PYTYLIKI_LINEAR_RESOURCE_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_LINEAR_RESOURCE_ABI 1u
#define PL_LINEAR_RESOURCE_MAX_SLOTS 256u
#define PL_LINEAR_RESOURCE_MAX_SHARED_BORROWS 32u

typedef enum {
    PL_LINEAR_KIND_FILE = 1,
    PL_LINEAR_KIND_MEMORY,
    PL_LINEAR_KIND_DEVICE,
    PL_LINEAR_KIND_DMA,
    PL_LINEAR_KIND_LIBRARY,
    PL_LINEAR_KIND_PROCESS
} pl_linear_kind_t;

typedef enum {
    PL_LINEAR_RIGHT_READ = UINT32_C(1) << 0,
    PL_LINEAR_RIGHT_WRITE = UINT32_C(1) << 1,
    PL_LINEAR_RIGHT_EXECUTE = UINT32_C(1) << 2,
    PL_LINEAR_RIGHT_RELEASE = UINT32_C(1) << 3,
    PL_LINEAR_RIGHT_MOVE = UINT32_C(1) << 4
} pl_linear_right_t;

typedef enum {
    PL_LINEAR_BORROW_SHARED = 1,
    PL_LINEAR_BORROW_EXCLUSIVE = 2
} pl_linear_borrow_mode_t;

typedef enum {
    PL_LINEAR_OK = 0,
    PL_LINEAR_INVALID_ARGUMENT,
    PL_LINEAR_TABLE_FULL,
    PL_LINEAR_STALE_HANDLE,
    PL_LINEAR_WRONG_KIND,
    PL_LINEAR_PERMISSION,
    PL_LINEAR_BORROW_CONFLICT,
    PL_LINEAR_BORROW_LIMIT,
    PL_LINEAR_STALE_LEASE,
    PL_LINEAR_ALREADY_RELEASED,
    PL_LINEAR_GENERATION_EXHAUSTED,
    PL_LINEAR_OWNER_EXHAUSTED
} pl_linear_status_t;

typedef struct {
    uint32_t slot;
    uint32_t generation;
    uint64_t owner_id;
    uint32_t kind;
    uint32_t rights;
} pl_linear_handle_t;

typedef struct {
    uint32_t slot;
    uint32_t generation;
    uint64_t lease_id;
    pl_linear_borrow_mode_t mode;
} pl_linear_lease_t;

typedef struct {
    uint32_t generation;
    uint32_t kind;
    uint32_t rights;
    uint32_t shared_count;
    uint64_t owner_id;
    uint64_t exclusive_lease_id;
    uint64_t shared_lease_ids[PL_LINEAR_RESOURCE_MAX_SHARED_BORROWS];
    uint8_t active;
    uint8_t retired;
} pl_linear_slot_t;

typedef struct {
    atomic_flag lock;
    uint64_t next_owner_id;
    uint64_t next_lease_id;
    uint32_t capacity;
    uint32_t initialized;
    pl_linear_slot_t slots[PL_LINEAR_RESOURCE_MAX_SLOTS];
} pl_linear_registry_t;

pl_linear_status_t pl_linear_registry_init(
    pl_linear_registry_t *registry, uint32_t capacity
);

pl_linear_status_t pl_linear_acquire(
    pl_linear_registry_t *registry,
    uint64_t owner_id,
    pl_linear_kind_t kind,
    uint32_t rights,
    pl_linear_handle_t *out_handle
);

pl_linear_status_t pl_linear_validate(
    pl_linear_registry_t *registry,
    pl_linear_handle_t handle,
    pl_linear_kind_t expected_kind,
    uint32_t required_rights
);

pl_linear_status_t pl_linear_can_move(
    pl_linear_registry_t *registry, pl_linear_handle_t handle
);

pl_linear_status_t pl_linear_move(
    pl_linear_registry_t *registry,
    pl_linear_handle_t handle,
    pl_linear_handle_t *out_handle
);

pl_linear_status_t pl_linear_release(
    pl_linear_registry_t *registry, pl_linear_handle_t handle
);

pl_linear_status_t pl_linear_borrow_begin(
    pl_linear_registry_t *registry,
    pl_linear_handle_t handle,
    pl_linear_borrow_mode_t mode,
    pl_linear_lease_t *out_lease
);

pl_linear_status_t pl_linear_borrow_validate(
    pl_linear_registry_t *registry,
    pl_linear_lease_t lease
);

pl_linear_status_t pl_linear_borrow_end(
    pl_linear_registry_t *registry,
    pl_linear_lease_t lease
);

pl_linear_status_t pl_linear_owner_read_check(
    pl_linear_registry_t *registry, pl_linear_handle_t handle
);

pl_linear_status_t pl_linear_owner_write_check(
    pl_linear_registry_t *registry, pl_linear_handle_t handle
);

const char *pl_linear_status_name(pl_linear_status_t status);

#ifdef __cplusplus
}
#endif
#endif
