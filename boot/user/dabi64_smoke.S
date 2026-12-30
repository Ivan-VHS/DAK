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
    subq $128, %rsp

    /* DakDabi64PlatformRequestV1: v1, 32 bytes, memory domain, request 42. */
    movl $1, 0(%rsp)
    movl $32, 4(%rsp)
    movl $3, 8(%rsp)
    movl $0, 12(%rsp)
    movq $42, 16(%rsp)
    movq $0, 24(%rsp)

    leaq 32(%rsp), %rsi
    movq $96, %rdx
    movq %rsp, %rdi
    movq $0x9001, %rax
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

    movq $2, %rax
    xorq %rdi, %rdi
    int $0x80

platform_failed:
    movq $2, %rax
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
