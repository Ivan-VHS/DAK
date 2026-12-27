#include "processor_arch.h"

#include <stdatomic.h>
#include <stddef.h>

#if defined(PYTYLIKI_HAVE_ASM_CPUID)
extern int pl_tr_asm_cpuid_leaf1(uint32_t *signature, uint32_t *initial_apic_id);
#endif

#if defined(PYTYLIKI_HAVE_ASM_CPU_RELAX)
extern void pl_tr_cpu_relax(void);
#endif

int pl_tr_arch_cpuid_leaf1(uint32_t *signature, uint32_t *initial_apic_id) {
    if (signature == NULL || initial_apic_id == NULL) {
        return PL_TR_ARCH_INVALID_ARGUMENT;
    }

    *signature = 0U;
    *initial_apic_id = 0U;

#if defined(PYTYLIKI_HAVE_ASM_CPUID)
    return pl_tr_asm_cpuid_leaf1(signature, initial_apic_id);
#else
    return PL_TR_ARCH_UNSUPPORTED;
#endif
}

void pl_tr_arch_cpu_relax(void) {
#if defined(PYTYLIKI_HAVE_ASM_CPU_RELAX)
    pl_tr_cpu_relax();
#else
    /* Compiler-only barrier: no hardware pause is claimed on unsupported targets. */
    atomic_signal_fence(memory_order_seq_cst);
#endif
}

uint32_t pl_tr_arch_assembly_features(void) {
    uint32_t features = 0U;
#if defined(PYTYLIKI_HAVE_ASM_CPUID)
    features |= PL_TR_ARCH_FEATURE_CPUID;
#endif
#if defined(PYTYLIKI_HAVE_ASM_CPU_RELAX)
    features |= PL_TR_ARCH_FEATURE_CPU_RELAX;
#endif
    return features;
}
