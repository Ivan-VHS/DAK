OPTION CASEMAP:NONE

.code
PUBLIC pl_tr_asm_cpuid_leaf1

; Windows x64 ABI: RCX=signature*, RDX=initial_apic_id*.
; CPUID clobbers EAX/EBX/ECX/EDX, so retain output pointers in volatile R8/R9.
; RBX is nonvolatile in the Windows x64 ABI.
pl_tr_asm_cpuid_leaf1 PROC FRAME
    mov r8, rcx
    mov r9, rdx
    push rbx
    .pushreg rbx
    .endprolog

    xor eax, eax
    cpuid
    cmp eax, 1
    jb no_leaf_one

    mov eax, 1
    xor ecx, ecx
    cpuid
    mov DWORD PTR [r8], eax
    shr ebx, 24
    mov DWORD PTR [r9], ebx
    xor eax, eax
    pop rbx
    ret

no_leaf_one:
    mov DWORD PTR [r8], 0
    mov DWORD PTR [r9], 0
    mov eax, -3
    pop rbx
    ret
pl_tr_asm_cpuid_leaf1 ENDP

END
