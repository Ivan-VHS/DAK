.text
.globl pl_tr_cpu_relax
.type pl_tr_cpu_relax, %function
pl_tr_cpu_relax:
    yield
    ret
.size pl_tr_cpu_relax, .-pl_tr_cpu_relax
.section .note.GNU-stack,"",%progbits
