.section .text
.code64
.extern DAK_x86_irq_dispatch

.macro DAK_IRQ_STUB vector
.global DAK_x86_irq_\vector
.type DAK_x86_irq_\vector,@function
DAK_x86_irq_\vector:
    pushq $\vector
    jmp DAK_x86_irq_common
.size DAK_x86_irq_\vector, .-DAK_x86_irq_\vector
.endm

DAK_IRQ_STUB 32
DAK_IRQ_STUB 33
DAK_IRQ_STUB 34
DAK_IRQ_STUB 35
DAK_IRQ_STUB 36
DAK_IRQ_STUB 37
DAK_IRQ_STUB 38
DAK_IRQ_STUB 39
DAK_IRQ_STUB 40
DAK_IRQ_STUB 41
DAK_IRQ_STUB 42
DAK_IRQ_STUB 43
DAK_IRQ_STUB 44
DAK_IRQ_STUB 45
DAK_IRQ_STUB 46
DAK_IRQ_STUB 47

.type DAK_x86_irq_common,@function
DAK_x86_irq_common:
    cld
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    movq %rsp, %r12
    movq 120(%r12), %rdi
    andq $-16, %rsp
    call DAK_x86_irq_dispatch
    movq %r12, %rsp

    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    addq $8, %rsp
    iretq
.size DAK_x86_irq_common, .-DAK_x86_irq_common

.section .note.GNU-stack,"",@progbits
