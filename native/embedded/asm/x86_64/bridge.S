.text
.globl duck_kernel_find_byte_x86_64
.type duck_kernel_find_byte_x86_64,@function
duck_kernel_find_byte_x86_64:
    testq %rdi, %rdi
    je .Lnone_duck
    testq %rsi, %rsi
    je .Lnone_duck
    movq %rdi, %r8
    movq %rsi, %rcx
    movzbl %dl, %eax
    repne scasb
    jne .Lnone_duck
    leaq -1(%rdi), %rax
    subq %r8, %rax
    ret
.Lnone_duck:
    movq $-1, %rax
    ret
.size duck_kernel_find_byte_x86_64, .-duck_kernel_find_byte_x86_64
.section .note.GNU-stack,"",@progbits
