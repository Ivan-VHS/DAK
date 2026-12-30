#ifndef DAK_USER_STACK_H
#define DAK_USER_STACK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_USER_STACK_ABI 1u
#define DAK_USER_STACK_MAX_ARGUMENTS 128u
#define DAK_USER_STACK_MAX_ENVIRONMENT 128u
#define DAK_USER_STACK_MAX_STRING_BYTES 4096u
#define DAK_USER_STACK_MAX_STRINGS_BYTES 65536u
#define DAK_USER_STACK_MAX_REGION_BYTES UINT64_C(0x00100000)

typedef enum dak_user_stack_status {
    DAK_USER_STACK_OK = 0,
    DAK_USER_STACK_INVALID_ARGUMENT = 1,
    DAK_USER_STACK_INVALID_STRING = 2,
    DAK_USER_STACK_LIMIT = 3,
    DAK_USER_STACK_RANGE = 4,
    DAK_USER_STACK_NO_SPACE = 5
} dak_user_stack_status;

/*
 * Host-testable x86-64 initial stack image:
 *
 *   rsp -> argc (u64)
 *          argv[0..argc-1] (u64 pointers), NULL
 *          envp[0..envc-1] (u64 pointers), NULL
 *          alignment padding
 *          NUL-terminated argument and environment strings
 *
 * The caller supplies an already mapped writable user stack region. This
 * helper only constructs bytes and virtual pointers; it does not map pages,
 * create a process, append an auxiliary vector, switch privilege level, or
 * install a DABI64 syscall frame.
 */
typedef struct dak_user_stack_layout_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint64_t stack_pointer;
    uint64_t argv;
    uint64_t envp;
    uint64_t argument_count;
    uint64_t environment_count;
    uint64_t bytes_used;
} dak_user_stack_layout_v1;

/*
 * Build a bounded initial argc/argv/envp image into memory.
 *
 * stack_memory[0] corresponds to stack_virtual_base. The region must be
 * writable and already mapped by the caller. argv[0] must be non-empty;
 * environment entries must use KEY=VALUE form with a non-empty key.
 *
 * On any error, stack_memory and out_layout are left unchanged.
 */
dak_user_stack_status dak_user_stack_build_v1(
    uint8_t *stack_memory,
    size_t stack_bytes,
    uint64_t stack_virtual_base,
    const char *const argv[],
    size_t argument_count,
    const char *const envp[],
    size_t environment_count,
    dak_user_stack_layout_v1 *out_layout
);

const char *dak_user_stack_status_name(dak_user_stack_status status);

#ifdef __cplusplus
}
#endif

#endif
