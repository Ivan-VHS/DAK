#include "syscall_policy.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define USER_LIMIT UINT64_C(0x40000000)
#define MAX_TRANSFER UINT64_C(65536)
#define MAX_PATH UINT64_C(1024)
static void test_live_syscalls(void) {
    const dak_syscall_descriptor *descriptor = dak_syscall_lookup(1u);
    assert(descriptor != NULL && strcmp(descriptor->name, "io.write") == 0);
    assert(descriptor->maturity == DAK_SYSCALL_MATURITY_IMPLEMENTED);
    assert(dak_syscall_validate_arguments(1u, 0u, 0u, 0u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_OK);
    assert(dak_syscall_validate_arguments(1u, 0u, 0x1000u, 256u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_OK);
    assert(dak_syscall_validate_arguments(2u, 0u, USER_LIMIT - 4u, 8u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_INVALID_ARGUMENT);
    assert(dak_syscall_validate_arguments(1u, 0u, 0x1000u, MAX_TRANSFER + 1u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_INVALID_ARGUMENT);
    assert(dak_syscall_validate_arguments(3u, 0x2000u, 12u, 0u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_OK);
    assert(dak_syscall_validate_arguments(3u, USER_LIMIT - 4u, 12u, 0u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_INVALID_ARGUMENT);
    assert(dak_syscall_validate_arguments(3u, 0x2000u, 0u, 0u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_INVALID_ARGUMENT);
    assert(dak_syscall_validate_arguments(4u, UINT64_MAX, 0u, 0u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_OK);
    assert(dak_syscall_validate_arguments(5u, 0u, 0u, 0u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_OK);
}
static void test_future_and_unknown_numbers_are_not_dispatched(void) {
    const dak_syscall_descriptor *planned = dak_syscall_lookup(10u);
    assert(planned != NULL && planned->maturity == DAK_SYSCALL_MATURITY_PLANNED);
    assert(dak_syscall_validate_arguments(10u, 0u, 0u, 0u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_NOT_IMPLEMENTED);
    assert(dak_syscall_lookup(999u) == NULL);
    assert(dak_syscall_validate_arguments(999u, 0u, 0u, 0u,
        USER_LIMIT, MAX_TRANSFER, MAX_PATH) == DAK_SYSCALL_POLICY_UNKNOWN_SYSCALL);
    assert(strcmp(dak_syscall_policy_status_name(DAK_SYSCALL_POLICY_OK), "ok") == 0);
}
int main(void) {
    test_live_syscalls();
    test_future_and_unknown_numbers_are_not_dispatched();
    return 0;
}
