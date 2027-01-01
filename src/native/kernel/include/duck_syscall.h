#ifndef DUCK_SYSCALL_H
#define DUCK_SYSCALL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_SYSCALL_MSR_EFER UINT32_C(0xc0000080)
#define DUCK_SYSCALL_MSR_STAR UINT32_C(0xc0000081)
#define DUCK_SYSCALL_MSR_LSTAR UINT32_C(0xc0000082)
#define DUCK_SYSCALL_MSR_SFMASK UINT32_C(0xc0000084)
#define DUCK_SYSCALL_MSR_GS_BASE UINT32_C(0xc0000101)
#define DUCK_SYSCALL_MSR_KERNEL_GS_BASE UINT32_C(0xc0000102)
#define DUCK_SYSCALL_EFER_SCE UINT64_C(0x00000001)
#define DUCK_SYSCALL_DEFAULT_SFMASK (UINT64_C(1)<<8u | UINT64_C(1)<<9u | UINT64_C(1)<<10u | UINT64_C(3)<<12u | UINT64_C(1)<<14u | UINT64_C(1)<<16u | UINT64_C(1)<<17u | UINT64_C(1)<<18u | UINT64_C(1)<<19u | UINT64_C(1)<<20u)

typedef struct duck_syscall_arch_frame {
    uint64_t r15, r14, r13, r12, r10, r9, r8;
    uint64_t rbp, rdi, rsi, rdx, rbx, rax, rcx, r11;
} duck_syscall_arch_frame;

typedef struct duck_syscall_context {
    const struct duck_syscall_table *table;
    uint64_t caller_id;
    uint64_t caller_capabilities;
} duck_syscall_context;

typedef struct duck_syscall_cpu_state {
    uint64_t kernel_stack_pointer;
    uint64_t user_stack_pointer;
    duck_syscall_context *context;
} duck_syscall_cpu_state;

typedef struct duck_syscall_msr_ops {
    void *context;
    int (*read)(void *context, uint32_t msr, uint64_t *value);
    int (*write)(void *context, uint32_t msr, uint64_t value);
} duck_syscall_msr_ops;

#if defined(__cplusplus)
static_assert(offsetof(duck_syscall_cpu_state, kernel_stack_pointer) == 0u,
              "SYSCALL GS kernel stack offset mismatch");
static_assert(offsetof(duck_syscall_cpu_state, user_stack_pointer) == 8u,
              "SYSCALL GS user stack offset mismatch");
static_assert(offsetof(duck_syscall_cpu_state, context) == 16u,
              "SYSCALL GS context offset mismatch");
static_assert(offsetof(duck_syscall_arch_frame, r15) == 0u &&
              offsetof(duck_syscall_arch_frame, rax) == 96u &&
              offsetof(duck_syscall_arch_frame, rcx) == 104u &&
              offsetof(duck_syscall_arch_frame, r11) == 112u,
              "SYSCALL assembly frame layout mismatch");
#else
_Static_assert(offsetof(duck_syscall_cpu_state, kernel_stack_pointer) == 0u,
               "SYSCALL GS kernel stack offset mismatch");
_Static_assert(offsetof(duck_syscall_cpu_state, user_stack_pointer) == 8u,
               "SYSCALL GS user stack offset mismatch");
_Static_assert(offsetof(duck_syscall_cpu_state, context) == 16u,
               "SYSCALL GS context offset mismatch");
_Static_assert(offsetof(duck_syscall_arch_frame, r15) == 0u &&
               offsetof(duck_syscall_arch_frame, rax) == 96u &&
               offsetof(duck_syscall_arch_frame, rcx) == 104u &&
               offsetof(duck_syscall_arch_frame, r11) == 112u,
               "SYSCALL assembly frame layout mismatch");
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
uint64_t duck_syscall_arch_dispatch(
    duck_syscall_arch_frame *frame,
    duck_syscall_context *context,
    uint64_t user_stack_pointer
);
duck_syscall_status duck_syscall_cpu_enable(
    const duck_syscall_msr_ops *ops,
    uint16_t kernel_code_selector,
    uint16_t user_star_base_selector,
    uint64_t entry_point,
    uint64_t kernel_gs_base,
    uint64_t user_gs_base,
    uint64_t sfmask
);
void duck_x86_64_syscall_entry(void);

#ifdef __cplusplus
}
#endif

#endif
