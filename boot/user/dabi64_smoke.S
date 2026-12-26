.section .text
.code64
.global _start
.type _start,@function

/*
 * First real DAK user process.
 * DABI64 syscall v1: RAX=operation, RDI=operation-specific argument,
 * RSI=user buffer, RDX=bounded byte count; INT 0x80 enters the CPL0 dispatcher.
 */
_start:
    movq $0xB001, %rax
    movq $1, %rdi
    leaq message(%rip), %rsi
    movq $(message_end - message), %rdx
    int $0x80

    cmpq $(message_end - message), %rax
    jne write_failed

    movq $0x1004, %rax
    xorq %rdi, %rdi
    int $0x80

write_failed:
    movq $0x1004, %rax
    movq $1, %rdi
    int $0x80
1:
    jmp 1b

message:
    .ascii "DAK_DABI64_RING3_OK\n"
message_end:
.size _start,.-_start

.section .note.GNU-stack,"",@progbits
