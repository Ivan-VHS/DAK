.section .text
.code64
.global _start
.type _start,@function

/*
 * Real CPL3 DABI64 smoke:
 *   RAX=0x9001, RDI=request, RSI=output, RDX=output capacity.
 * The kernel replaces the user sequence with the process-owned sequence,
 * copies the request through validated user pages and returns 12 I64 fields.
 */
_start:
    movq $0xB001, %rax
    movq $1, %rdi
    leaq message(%rip), %rsi
    movq $(message_end - message), %rdx
    int $0x80

    cmpq $96, %rax
    jne platform_failed
    cmpq $1, 32(%rsp)       /* ABI version */
    jne platform_failed
    cmpq $3, 40(%rsp)       /* memory domain */
    jne platform_failed
    cmpq $42, 48(%rsp)      /* request id */
    jne platform_failed
    cmpq $1, 56(%rsp)       /* provider generation */
    jne platform_failed
    cmpq $6, 64(%rsp)       /* six memory metrics */
    jne platform_failed
    cmpq $0, 72(%rsp)       /* total pages must be non-zero */
    jle platform_failed
    cmpq $4096, 112(%rsp)   /* native page size */
    jne platform_failed
    cmpq $0, 120(%rsp)      /* unused metric slot */
    jne platform_failed

    /* Verify frame allocator conservation: total == free + allocated. */
    movq 80(%rsp), %rax
    addq 88(%rsp), %rax
    cmpq 72(%rsp), %rax
    jne platform_failed

    movq $1, %rax
    movq $1, %rdi
    leaq success_message(%rip), %rsi
    movq $(success_message_end - success_message), %rdx
    int $0x80
    cmpq $(success_message_end - success_message), %rax
    jne platform_failed

    movq $0x1004, %rax
    xorq %rdi, %rdi
    int $0x80

write_failed:
    movq $0x1004, %rax
    movq $1, %rdi
    int $0x80
1:
    cli
    hlt
    jmp 1b

success_message:
    .ascii "DAK_DABI64_RING3_PLATFORM_READ_OK\n"
success_message_end:
.size _start,.-_start

.section .note.GNU-stack,"",@progbits
