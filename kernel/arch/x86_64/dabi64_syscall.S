.section .text
.code64
.global dakos_x86_dabi64_syscall_entry
.type dakos_x86_dabi64_syscall_entry,@function
.extern dakos_dabi64_syscall_dispatch

/*
 * DABI64 process-frame v1 layout:
 * r15..r8, rdi, rsi, rbp, rdx, rcx, rbx, rax,
 * user RIP, CS, RFLAGS, RSP, SS.
 * The first 15 slots are pushed here; the final five are the CPU's CPL3
 * interrupt frame. Keep the C layout statically asserted against this order.
 */
dakos_x86_dabi64_syscall_entry:
    cld
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rbp
    pushq %rsi
    pushq %rdi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    movq %rsp, %r12
    movq %rsp, %rdi
    andq $-16, %rsp
    call dakos_dabi64_syscall_dispatch
    movq %r12, %rsp

    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rdi
    popq %rsi
    popq %rbp
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    iretq
.size dakos_x86_dabi64_syscall_entry,.-dakos_x86_dabi64_syscall_entry

.section .note.GNU-stack,"",@progbits
