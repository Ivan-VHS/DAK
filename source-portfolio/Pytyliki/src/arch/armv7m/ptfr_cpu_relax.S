.syntax unified
.thumb
.section .text.pl_tr_cpu_relax,"ax",%progbits
.global pl_tr_cpu_relax
.type pl_tr_cpu_relax, %function
.thumb_func
pl_tr_cpu_relax:
    yield
    bx lr
.size pl_tr_cpu_relax, .-pl_tr_cpu_relax
.section .note.GNU-stack,"",%progbits
