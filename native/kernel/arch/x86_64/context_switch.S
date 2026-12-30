.text
.p2align 4
.global duck_x86_64_context_switch
.type duck_x86_64_context_switch,@function
duck_x86_64_context_switch:
    pushq %rbx
    pushq %rbp
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rsp, (%rdi)
    movq %rsi, %rsp
    movq %rdx, %rdi
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbp
    popq %rbx
    ret
.size duck_x86_64_context_switch, .-duck_x86_64_context_switch

.section .note.GNU-stack,"",@progbits
