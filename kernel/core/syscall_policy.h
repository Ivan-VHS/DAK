#ifndef DAK_SYSCALL_POLICY_H
#define DAK_SYSCALL_POLICY_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum dak_syscall_policy_status {
    DAK_SYSCALL_POLICY_OK = 0,
    DAK_SYSCALL_POLICY_INVALID_ARGUMENT,
    DAK_SYSCALL_POLICY_UNKNOWN_SYSCALL,
    DAK_SYSCALL_POLICY_NOT_IMPLEMENTED
} dak_syscall_policy_status;
typedef enum dak_syscall_maturity {
    DAK_SYSCALL_MATURITY_IMPLEMENTED = 1,
    DAK_SYSCALL_MATURITY_PLANNED = 2
} dak_syscall_maturity;
typedef enum dak_syscall_argument_rule {
    DAK_SYSCALL_ARGUMENTS_NONE = 0,
    DAK_SYSCALL_ARGUMENTS_TRANSFER,
    DAK_SYSCALL_ARGUMENTS_PATH,
    DAK_SYSCALL_ARGUMENTS_DESCRIPTOR
} dak_syscall_argument_rule;
typedef struct dak_syscall_descriptor {
    uint64_t number;
    const char *name;
    dak_syscall_maturity maturity;
    dak_syscall_argument_rule argument_rule;
} dak_syscall_descriptor;
/* Live and planned ABI numbers are explicit; planned calls have no handler. */
const dak_syscall_descriptor *dak_syscall_lookup(uint64_t number);
/* Validates user pointer/length shape only. This is not an ACL or capability grant. */
dak_syscall_policy_status dak_syscall_validate_arguments(
    uint64_t number, uint64_t arg0, uint64_t arg1, uint64_t arg2,
    uint64_t user_limit, uint64_t maximum_transfer, uint64_t maximum_path_length);
const char *dak_syscall_policy_status_name(dak_syscall_policy_status status);
#ifdef __cplusplus
}
#endif
#endif
