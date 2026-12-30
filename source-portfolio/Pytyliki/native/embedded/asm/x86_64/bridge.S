.text
.globl pty_embedded_find_byte_x86_64
.type pty_embedded_find_byte_x86_64,@function
pty_embedded_find_byte_x86_64:
    testq %rdi, %rdi
    je .Lnone_pty
    testq %rsi, %rsi
    je .Lnone_pty
    movq %rdi, %r8
    movq %rsi, %rcx
    movzbl %dl, %eax
    repne scasb
    jne .Lnone_pty
    leaq -1(%rdi), %rax
    subq %r8, %rax
    ret
.Lnone_pty:
    movq $-1, %rax
    ret
.size pty_embedded_find_byte_x86_64, .-pty_embedded_find_byte_x86_64
.section .note.GNU-stack,"",@progbits
