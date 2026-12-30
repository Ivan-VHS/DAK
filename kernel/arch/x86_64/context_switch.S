.section .text
.code64

/*
 * SysV x86-64 call boundary:
 *   RDI = address where the outgoing RSP is saved
 *   RSI = incoming saved RSP
 * Save RDI as well so a new thread receives its first function argument.
 */
.global duckos_x86_64_context_switch
.type duckos_x86_64_context_switch,@function
duckos_x86_64_context_switch:
    cld
    pushq %rbp
    pushq %rbx
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    pushq %rdi
    movq %rsp, (%rdi)
    movq %rsi, %rsp
    popq %rdi
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbx
    popq %rbp
    ret
.size duckos_x86_64_context_switch, .-duckos_x86_64_context_switch

/*
 * First-run trampoline. The exit trampoline is already at (%rsp). Calling
 * through R12 gives the thread its SysV argument in RDI and proper alignment.
 */
.global duckos_x86_64_thread_bootstrap
.type duckos_x86_64_thread_bootstrap,@function
duckos_x86_64_thread_bootstrap:
    cld
    sti
    call *%r12
    ret
.size duckos_x86_64_thread_bootstrap, .-duckos_x86_64_thread_bootstrap

.section .note.GNU-stack,"",@progbits
