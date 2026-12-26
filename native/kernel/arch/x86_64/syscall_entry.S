.text
.p2align 4
.global duck_x86_64_syscall_entry
.type duck_x86_64_syscall_entry,@function
duck_x86_64_syscall_entry:
    /* User GS -> per-CPU kernel GS; offsets 0/8/16 are ABI-defined. */
    swapgs
    movq %rsp, %gs:8
    movq %gs:0, %rsp

    /* Save the complete user general-purpose register set used by the ABI. */
    pushq %r11
    pushq %rcx
    pushq %rax
    pushq %rbx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    /* The per-CPU kernel stack is 16-byte aligned before the first push. */
    subq $8, %rsp
    leaq 8(%rsp), %rdi
    movq %gs:16, %rsi
    movq %gs:8, %rdx
    call duck_syscall_arch_dispatch
    addq $8, %rsp

    /* Restore user registers; RAX carries the syscall result. */
    movq 0(%rsp), %r15
    movq 8(%rsp), %r14
    movq 16(%rsp), %r13
    movq 24(%rsp), %r12
    movq 32(%rsp), %r10
    movq 40(%rsp), %r9
    movq 48(%rsp), %r8
    movq 56(%rsp), %rbp
    movq 64(%rsp), %rdi
    movq 72(%rsp), %rsi
    movq 80(%rsp), %rdx
    movq 88(%rsp), %rbx
    movq %rax, %rax
    movq 104(%rsp), %rcx
    movq 112(%rsp), %r11
    movq %gs:8, %rsp
    swapgs
    sysretq
.size duck_x86_64_syscall_entry, .-duck_x86_64_syscall_entry

.section .note.GNU-stack,"",@progbits
