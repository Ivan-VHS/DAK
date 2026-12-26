#ifndef DUCKOS_X86_64_CONTEXT_H
#define DUCKOS_X86_64_CONTEXT_H

#include "scheduler.h"

#include <stddef.h>
#include <stdint.h>

/*
 * Initial stack image consumed by context_switch.S:
 * RDI, R15, R14, R13, R12, RBX, RBP, then RET into RIP.
 * R12 carries the thread entry; RIP points at the interrupt-enabling bootstrap.
 */
typedef struct {
    uintptr_t rdi;
    uintptr_t r15;
    uintptr_t r14;
    uintptr_t r13;
    uintptr_t r12;
    uintptr_t rbx;
    uintptr_t rbp;
    uintptr_t rip;
} duckos_x86_64_context_frame;

int duckos_x86_64_context_frame_init(
    void *stack_base, size_t stack_bytes,
    uintptr_t entry, uintptr_t argument, uintptr_t exit_trampoline,
    uintptr_t *saved_stack_pointer
);

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
void duckos_x86_64_context_switch(
    uintptr_t *old_stack_pointer, uintptr_t new_stack_pointer
);
void duckos_x86_64_thread_bootstrap(void);
void duckos_x86_64_scheduler_context_switch(
    void *context, uintptr_t *old_stack_pointer, uintptr_t new_stack_pointer
);
uint64_t duckos_x86_64_irq_save(void *context);
void duckos_x86_64_irq_restore(void *context, uint64_t state);
void duckos_x86_64_scheduler_platform(duckos_sched_platform *platform);
#endif

#endif
