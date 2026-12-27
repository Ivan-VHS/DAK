.text
.globl opl_evidence_find_byte_x86_64
.type opl_evidence_find_byte_x86_64,@function
opl_evidence_find_byte_x86_64:
    testq %rdi, %rdi
    je .Lnone_oplague
    testq %rsi, %rsi
    je .Lnone_oplague
    movq %rdi, %r8
    movq %rsi, %rcx
    movzbl %dl, %eax
    repne scasb
    jne .Lnone_oplague
    leaq -1(%rdi), %rax
    subq %r8, %rax
    ret
.Lnone_oplague:
    movq $-1, %rax
    ret
.size opl_evidence_find_byte_x86_64, .-opl_evidence_find_byte_x86_64
.section .note.GNU-stack,"",@progbits
