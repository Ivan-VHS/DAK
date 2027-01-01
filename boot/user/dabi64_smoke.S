.section .text
.code64
.global _start
.type _start,@function

/*
 * DABI64 Ring 3 initial-stack contract:
 *   RSP + 0  = argc
 *   RSP + 8  = argv[0]
 *   RSP + 16 = argv NULL
 *   RSP + 24 = envp[0]
 *   RSP + 32 = envp[1]
 *   RSP + 40 = envp NULL
 *
 * The test validates the real initial process stack, writes one serial marker
 * through the DABI64 console operation, then exits through PROCESS_EXIT.
 */
_start:
    testq $15, %rsp
    jne .Lfailed
    cmpq $1, 0(%rsp)
    jne .Lfailed
    cmpq $0, 16(%rsp)
    jne .Lfailed
    cmpq $0, 40(%rsp)
    jne .Lfailed

    movq 8(%rsp), %rsi
    leaq .Lexpected_argv0(%rip), %rdi
    call .Lstring_equal
    testl %eax, %eax
    jz .Lfailed

    movq 24(%rsp), %rsi
    leaq .Lexpected_env0(%rip), %rdi
    call .Lstring_equal
    testl %eax, %eax
    jz .Lfailed

    movq 32(%rsp), %rsi
    leaq .Lexpected_env1(%rip), %rdi
    call .Lstring_equal
    testl %eax, %eax
    jz .Lfailed

    movq $0xB001, %rax
    movq $1, %rdi
    leaq .Lsuccess_message(%rip), %rsi
    movq $(.Lsuccess_message_end - .Lsuccess_message), %rdx
    int $0x80
    cmpq $(.Lsuccess_message_end - .Lsuccess_message), %rax
    jne .Lfailed

    movq $0x1004, %rax
    xorq %rdi, %rdi
    int $0x80
.Lhalt:
    cli
    hlt
    jmp .Lhalt
.size _start, .-_start

.type .Lstring_equal,@function
.Lstring_equal:
.Lcompare:
    movb (%rdi), %al
    cmpb (%rsi), %al
    jne .Lnot_equal
    testb %al, %al
    je .Lequal
    incq %rdi
    incq %rsi
    jmp .Lcompare
.Lequal:
    movl $1, %eax
    ret
.Lnot_equal:
    xorl %eax, %eax
    ret

.Lfailed:
    movq $0x1004, %rax
    movq $1, %rdi
    int $0x80
    jmp .Lhalt

.section .rodata
.Lexpected_argv0:
    .asciz "dabi64-smoke"
.Lexpected_env0:
    .asciz "DAK_OS=DAK"
.Lexpected_env1:
    .asciz "DAK_ABI=DABI64/1"
.Lsuccess_message:
    .ascii "DAK_DABI64_RING3_OK argc=1 envc=2 argv-envp-validated\n"
.Lsuccess_message_end:

.section .note.GNU-stack,"",@progbits
