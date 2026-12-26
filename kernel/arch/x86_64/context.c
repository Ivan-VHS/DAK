#include "context.h"

#include <limits.h>
#include <stddef.h>

_Static_assert(sizeof(duckos_x86_64_context_frame) == 8U * sizeof(uintptr_t),
               "context frame must match the x86_64 assembly save order");
_Static_assert(offsetof(duckos_x86_64_context_frame, rdi) == 0U,
               "context RDI offset mismatch");
_Static_assert(offsetof(duckos_x86_64_context_frame, r15) == 1U * sizeof(uintptr_t),
               "context R15 offset mismatch");
_Static_assert(offsetof(duckos_x86_64_context_frame, r14) == 2U * sizeof(uintptr_t),
               "context R14 offset mismatch");
_Static_assert(offsetof(duckos_x86_64_context_frame, r13) == 3U * sizeof(uintptr_t),
               "context R13 offset mismatch");
_Static_assert(offsetof(duckos_x86_64_context_frame, r12) == 4U * sizeof(uintptr_t),
               "context R12 offset mismatch");
_Static_assert(offsetof(duckos_x86_64_context_frame, rbx) == 5U * sizeof(uintptr_t),
               "context RBX offset mismatch");
_Static_assert(offsetof(duckos_x86_64_context_frame, rbp) == 6U * sizeof(uintptr_t),
               "context RBP offset mismatch");
_Static_assert(offsetof(duckos_x86_64_context_frame, rip) == 7U * sizeof(uintptr_t),
               "context RIP offset mismatch");

int duckos_x86_64_context_frame_init(
    void *stack_base, size_t stack_bytes,
    uintptr_t entry, uintptr_t argument, uintptr_t exit_trampoline,
    uintptr_t *saved_stack_pointer
) {
    if (stack_base == NULL || saved_stack_pointer == NULL ||
        entry == 0U || exit_trampoline == 0U || stack_bytes < 256U)
        return 0;

    const uintptr_t base = (uintptr_t)stack_base;
    if (stack_bytes > (size_t)(UINTPTR_MAX - base)) return 0;
    const uintptr_t end = base + (uintptr_t)stack_bytes;
    if (end < sizeof(uintptr_t)) return 0;

    /*
     * The restored register frame starts on a 16-byte boundary. Its return
     * slot is immediately after the frame and remains inside the supplied
     * stack even when the stack end itself is not 16-byte aligned.
     */
    const uintptr_t return_slot =
        (end - sizeof(uintptr_t)) & ~(uintptr_t)0x0fU;
    if (return_slot < base ||
        return_slot - base < sizeof(duckos_x86_64_context_frame))
        return 0;

    const uintptr_t frame_address =
        return_slot - sizeof(duckos_x86_64_context_frame);
    if ((frame_address & (uintptr_t)0x0fU) != 0U) return 0;

    duckos_x86_64_context_frame *frame =
        (duckos_x86_64_context_frame *)frame_address;
    frame->rdi = argument;
    frame->r15 = 0U;
    frame->r14 = 0U;
    frame->r13 = 0U;
    frame->r12 = entry;
    frame->rbx = 0U;
    frame->rbp = 0U;
    frame->rip = (uintptr_t)duckos_x86_64_thread_bootstrap;
    *(uintptr_t *)return_slot = exit_trampoline;
    *saved_stack_pointer = frame_address;
    return 1;
}

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
void duckos_x86_64_scheduler_context_switch(
    void *context, uintptr_t *old_stack_pointer, uintptr_t new_stack_pointer
) {
    (void)context;
    duckos_x86_64_context_switch(old_stack_pointer, new_stack_pointer);
}

uint64_t duckos_x86_64_irq_save(void *context) {
    (void)context;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    uint64_t flags;
    __asm__ volatile ("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
    return flags;
#else
    return 0U;
#endif
}

void duckos_x86_64_irq_restore(void *context, uint64_t state) {
    (void)context;
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
    if ((state & (UINT64_C(1) << 9)) != 0U)
        __asm__ volatile ("sti" : : : "memory");
    else
        __asm__ volatile ("cli" : : : "memory");
#else
    (void)state;
#endif
}

void duckos_x86_64_scheduler_platform(duckos_sched_platform *platform) {
    if (platform == NULL) return;
    platform->irq_context = NULL;
    platform->irq_save = duckos_x86_64_irq_save;
    platform->irq_restore = duckos_x86_64_irq_restore;
    platform->switch_context = NULL;
    platform->context_switch = duckos_x86_64_scheduler_context_switch;
}

#endif
