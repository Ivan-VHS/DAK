.text
.globl k3_group_sequence_valid_x86_64
.type k3_group_sequence_valid_x86_64,@function
k3_group_sequence_valid_x86_64:
    testq %rdi, %rdi
    je .Linvalid_k3
    testq %rsi, %rsi
    je .Linvalid_k3
    cmpq $4096, %rsi
    ja .Linvalid_k3
    xorq %rcx, %rcx
.Lloop_k3:
    cmpw $999, (%rdi,%rcx,2)
    ja .Linvalid_k3
    incq %rcx
    cmpq %rsi, %rcx
    jne .Lloop_k3
    movl $1, %eax
    ret
.Linvalid_k3:
    xorl %eax, %eax
    ret
.size k3_group_sequence_valid_x86_64, .-k3_group_sequence_valid_x86_64
.section .note.GNU-stack,"",@progbits
