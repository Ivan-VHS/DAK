#include "linear_resource.h"

#include <assert.h>
#include <stdio.h>

static void test_move_invalidates_old_owner(void) {
    pl_linear_registry_t registry;
    pl_linear_handle_t owner, moved;
    assert(pl_linear_registry_init(&registry, 4u) == PL_LINEAR_OK);
    assert(pl_linear_acquire(&registry, 7u, PL_LINEAR_KIND_MEMORY,
        PL_LINEAR_RIGHT_READ | PL_LINEAR_RIGHT_WRITE | PL_LINEAR_RIGHT_RELEASE | PL_LINEAR_RIGHT_MOVE,
        &owner) == PL_LINEAR_OK);
    assert(pl_linear_move(&registry, owner, &moved) == PL_LINEAR_OK);
    assert(pl_linear_validate(&registry, owner, PL_LINEAR_KIND_MEMORY,
        PL_LINEAR_RIGHT_READ) == PL_LINEAR_STALE_HANDLE);
    assert(pl_linear_validate(&registry, moved, PL_LINEAR_KIND_MEMORY,
        PL_LINEAR_RIGHT_READ) == PL_LINEAR_OK);
    assert(pl_linear_release(&registry, moved) == PL_LINEAR_OK);
    assert(pl_linear_release(&registry, moved) == PL_LINEAR_STALE_HANDLE);
}

static void test_shared_and_exclusive_borrows(void) {
    pl_linear_registry_t registry;
    pl_linear_handle_t owner;
    pl_linear_lease_t first, second, exclusive;
    assert(pl_linear_registry_init(&registry, 2u) == PL_LINEAR_OK);
    assert(pl_linear_acquire(&registry, 1u, PL_LINEAR_KIND_FILE,
        PL_LINEAR_RIGHT_READ | PL_LINEAR_RIGHT_WRITE | PL_LINEAR_RIGHT_RELEASE, &owner) == PL_LINEAR_OK);
    assert(pl_linear_borrow_begin(&registry, owner, PL_LINEAR_BORROW_SHARED, &first) == PL_LINEAR_OK);
    assert(pl_linear_borrow_begin(&registry, owner, PL_LINEAR_BORROW_SHARED, &second) == PL_LINEAR_OK);
    assert(pl_linear_borrow_validate(&registry, first) == PL_LINEAR_OK);
    assert(pl_linear_borrow_begin(&registry, owner, PL_LINEAR_BORROW_EXCLUSIVE, &exclusive) == PL_LINEAR_BORROW_CONFLICT);
    assert(pl_linear_release(&registry, owner) == PL_LINEAR_BORROW_CONFLICT);
    assert(pl_linear_owner_write_check(&registry, owner) == PL_LINEAR_BORROW_CONFLICT);
    assert(pl_linear_owner_read_check(&registry, owner) == PL_LINEAR_OK);
    assert(pl_linear_borrow_end(&registry, first) == PL_LINEAR_OK);
    assert(pl_linear_borrow_end(&registry, second) == PL_LINEAR_OK);
    assert(pl_linear_borrow_begin(&registry, owner, PL_LINEAR_BORROW_EXCLUSIVE, &exclusive) == PL_LINEAR_OK);
    assert(pl_linear_owner_read_check(&registry, owner) == PL_LINEAR_BORROW_CONFLICT);
    assert(pl_linear_can_move(&registry, owner) == PL_LINEAR_BORROW_CONFLICT);
    assert(pl_linear_borrow_validate(&registry, exclusive) == PL_LINEAR_OK);
    assert(pl_linear_borrow_end(&registry, exclusive) == PL_LINEAR_OK);
    assert(pl_linear_borrow_validate(&registry, exclusive) == PL_LINEAR_STALE_LEASE);
    assert(pl_linear_release(&registry, owner) == PL_LINEAR_OK);
}

static void test_kind_rights_capacity_and_stale_generation(void) {
    pl_linear_registry_t registry;
    pl_linear_handle_t first, second;
    assert(pl_linear_registry_init(&registry, 1u) == PL_LINEAR_OK);
    assert(pl_linear_validate(NULL, first, PL_LINEAR_KIND_DEVICE, PL_LINEAR_RIGHT_READ) == PL_LINEAR_INVALID_ARGUMENT);
    assert(pl_linear_acquire(&registry, 2u, PL_LINEAR_KIND_DEVICE,
        PL_LINEAR_RIGHT_READ | PL_LINEAR_RIGHT_RELEASE, &first) == PL_LINEAR_OK);
    assert(pl_linear_validate(&registry, first, PL_LINEAR_KIND_FILE,
        PL_LINEAR_RIGHT_READ) == PL_LINEAR_WRONG_KIND);
    assert(pl_linear_validate(&registry, first, PL_LINEAR_KIND_DEVICE,
        PL_LINEAR_RIGHT_WRITE) == PL_LINEAR_PERMISSION);
    assert(pl_linear_acquire(&registry, 2u, PL_LINEAR_KIND_FILE,
        PL_LINEAR_RIGHT_READ, &second) == PL_LINEAR_TABLE_FULL);
    assert(pl_linear_release(&registry, first) == PL_LINEAR_OK);
    assert(pl_linear_acquire(&registry, 3u, PL_LINEAR_KIND_FILE,
        PL_LINEAR_RIGHT_READ, &second) == PL_LINEAR_OK);
    assert(second.generation != first.generation);
    assert(pl_linear_validate(&registry, first, PL_LINEAR_KIND_DEVICE,
        PL_LINEAR_RIGHT_READ) == PL_LINEAR_STALE_HANDLE);
}

static void test_null_registry_is_rejected_before_locking(void) {
    pl_linear_handle_t handle = {0u, 0u, 0u, 0u, 0u};
    pl_linear_lease_t lease = {0u, 0u, 0u, PL_LINEAR_BORROW_SHARED};
    assert(pl_linear_can_move(NULL, handle) == PL_LINEAR_INVALID_ARGUMENT);
    assert(pl_linear_move(NULL, handle, &handle) == PL_LINEAR_INVALID_ARGUMENT);
    assert(pl_linear_release(NULL, handle) == PL_LINEAR_INVALID_ARGUMENT);
    assert(pl_linear_borrow_begin(NULL, handle, PL_LINEAR_BORROW_SHARED, &lease) == PL_LINEAR_INVALID_ARGUMENT);
    assert(pl_linear_borrow_validate(NULL, lease) == PL_LINEAR_INVALID_ARGUMENT);
    assert(pl_linear_borrow_end(NULL, lease) == PL_LINEAR_INVALID_ARGUMENT);
    assert(pl_linear_owner_read_check(NULL, handle) == PL_LINEAR_INVALID_ARGUMENT);
    assert(pl_linear_owner_write_check(NULL, handle) == PL_LINEAR_INVALID_ARGUMENT);
}

int main(void) {
    test_null_registry_is_rejected_before_locking();
    test_move_invalidates_old_owner();
    test_shared_and_exclusive_borrows();
    test_kind_rights_capacity_and_stale_generation();
    puts("Pytyliki linear resource and borrow lease tests passed");
    return 0;
}
