#ifndef DUCK_SYSCALL_H
#define DUCK_SYSCALL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_SYSCALL_MAX 64u
#define DUCK_SYSCALL_USER_TOP UINT64_C(0x00007fffffffffff)

typedef struct duck_syscall_frame {
    uint64_t number;
    uint64_t arguments[6];
    uint64_t instruction_pointer;
    uint64_t user_stack_pointer;
    uint64_t flags;
} duck_syscall_frame;

typedef int64_t (*duck_syscall_handler)(
    void *context,
    uint64_t caller_id,
    const uint64_t arguments[6]
);

typedef struct duck_syscall_entry {
    duck_syscall_handler handler;
    void *context;
    uint64_t required_capabilities;
} duck_syscall_entry;

typedef struct duck_syscall_table {
    duck_syscall_entry entries[DUCK_SYSCALL_MAX];
} duck_syscall_table;

typedef enum duck_syscall_status {
    DUCK_SYSCALL_OK = 0,
    DUCK_SYSCALL_INVALID_ARGUMENT = 1,
    DUCK_SYSCALL_NOT_REGISTERED = 2,
    DUCK_SYSCALL_PERMISSION_DENIED = 3,
    DUCK_SYSCALL_INVALID_USER_CONTEXT = 4
} duck_syscall_status;

void duck_syscall_table_init(duck_syscall_table *table);
duck_syscall_status duck_syscall_register(
    duck_syscall_table *table, uint64_t number,
    uint64_t required_capabilities, duck_syscall_handler handler, void *context
);
duck_syscall_status duck_syscall_dispatch(
    const duck_syscall_table *table,
    const duck_syscall_frame *frame,
    uint64_t caller_id,
    uint64_t caller_capabilities,
    uint64_t *result
);
int duck_syscall_user_range_valid(uint64_t address, uint64_t length);

#ifdef __cplusplus
}
#endif

#endif
