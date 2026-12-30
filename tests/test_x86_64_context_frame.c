#include "context.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_initial_frame_matches_assembly(void) {
    _Alignas(16) unsigned char stack[512] = {0};
    const uintptr_t entry = (uintptr_t)0x12345000U;
    const uintptr_t argument = (uintptr_t)0xabcdefU;
    const uintptr_t exit_trampoline = (uintptr_t)0x12346000U;
    uintptr_t saved_stack_pointer = 0U;

    assert(duckos_x86_64_context_frame_init(
        stack, sizeof(stack), entry, argument, exit_trampoline,
        &saved_stack_pointer
    ) == 1);
    assert((saved_stack_pointer & (uintptr_t)0x0fU) == 0U);

    const duckos_x86_64_context_frame *frame =
        (const duckos_x86_64_context_frame *)saved_stack_pointer;
    assert(frame->rdi == argument);
    assert(frame->r15 == 0U);
    assert(frame->r14 == 0U);
    assert(frame->r13 == 0U);
    assert(frame->r12 == entry);
    assert(frame->rbx == 0U);
    assert(frame->rbp == 0U);
    assert(frame->rip == (uintptr_t)duckos_x86_64_thread_bootstrap);
    assert(*(const uintptr_t *)(saved_stack_pointer + sizeof(*frame)) ==
           exit_trampoline);

    assert(saved_stack_pointer >= (uintptr_t)stack);
    assert(saved_stack_pointer + sizeof(*frame) + sizeof(uintptr_t) <=
           (uintptr_t)stack + sizeof(stack));
}

static void test_invalid_frame_inputs(void) {
    _Alignas(16) unsigned char stack[512] = {0};
    uintptr_t saved_stack_pointer = (uintptr_t)0x5555U;

    assert(duckos_x86_64_context_frame_init(
        NULL, sizeof(stack), 1U, 2U, 3U, &saved_stack_pointer
    ) == 0);
    assert(duckos_x86_64_context_frame_init(
        stack, 255U, 1U, 2U, 3U, &saved_stack_pointer
    ) == 0);
    assert(duckos_x86_64_context_frame_init(
        stack, sizeof(stack), 0U, 2U, 3U, &saved_stack_pointer
    ) == 0);
    assert(duckos_x86_64_context_frame_init(
        stack, sizeof(stack), 1U, 2U, 0U, &saved_stack_pointer
    ) == 0);
    assert(duckos_x86_64_context_frame_init(
        stack, sizeof(stack), 1U, 2U, 3U, NULL
    ) == 0);
    assert(saved_stack_pointer == (uintptr_t)0x5555U);

    void *overflowing_stack =
        (void *)(uintptr_t)(UINTPTR_MAX - (uintptr_t)127U);
    assert(duckos_x86_64_context_frame_init(
        overflowing_stack, 256U, 1U, 2U, 3U, &saved_stack_pointer
    ) == 0);
}

int main(void) {
    test_initial_frame_matches_assembly();
    test_invalid_frame_inputs();
    puts("x86-64 context frame tests passed");
    return 0;
}
