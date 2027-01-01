.section .text
.code64
.global dakos_x86_enter_user
.type dakos_x86_enter_user,@function

/* void dakos_x86_enter_user(uint64_t rip, uint64_t rsp); */
dakos_x86_enter_user:
    cli
    movw $0x1b, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs

    pushq $0x1b
    pushq %rsi
    pushq $0x2
    pushq $0x23
    pushq %rdi
    iretq
.size dakos_x86_enter_user,.-dakos_x86_enter_user

.section .note.GNU-stack,"",@progbits
