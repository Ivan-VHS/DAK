.text
.globl ventu_gain_q15_x86_64
.type ventu_gain_q15_x86_64,@function
ventu_gain_q15_x86_64:
    movswq %di, %rax
    movslq %esi, %rcx
    imulq %rcx, %rax
    testq %rax, %rax
    js .Lnegative_ventu
    addq $16384, %rax
    sarq $15, %rax
    jmp .Lclamp_ventu
.Lnegative_ventu:
    negq %rax
    addq $16384, %rax
    sarq $15, %rax
    negq %rax
.Lclamp_ventu:
    cmpq $32767, %rax
    jle .Lcheck_low_ventu
    movl $32767, %eax
    ret
.Lcheck_low_ventu:
    cmpq $-32768, %rax
    jge .Ldone_ventu
    movl $-32768, %eax
.Ldone_ventu:
    ret
.size ventu_gain_q15_x86_64, .-ventu_gain_q15_x86_64
.section .note.GNU-stack,"",@progbits
