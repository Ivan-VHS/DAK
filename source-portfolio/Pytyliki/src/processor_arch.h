#ifndef PYTYLIKI_PROCESSOR_ARCH_H
#define PYTYLIKI_PROCESSOR_ARCH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    PL_TR_ARCH_OK = 0,
    PL_TR_ARCH_INVALID_ARGUMENT = -1,
    PL_TR_ARCH_UNSUPPORTED = -2,
    PL_TR_ARCH_FEATURE_UNAVAILABLE = -3
};

#define PL_TR_ARCH_FEATURE_CPUID (UINT32_C(1) << 0)
#define PL_TR_ARCH_FEATURE_CPU_RELAX (UINT32_C(1) << 1)

/* Reads CPUID leaf 1 on supported x86-64 Assembly builds. On success, outputs
 * match EAX and the initial APIC ID field of EBX. A missing leaf returns
 * FEATURE_UNAVAILABLE. A target without an Assembly implementation returns
 * UNSUPPORTED and zeros both outputs. Invalid pointers return INVALID_ARGUMENT
 * without changing the other output. */
int pl_tr_arch_cpuid_leaf1(uint32_t *signature, uint32_t *initial_apic_id);

/* Emits the target's spin-loop hint where a matching Assembly unit is linked.
 * The fallback is a compiler-only barrier, not a hardware synchronization fence. */
void pl_tr_arch_cpu_relax(void);

/* Reports the Assembly entry points selected at configure time. */
uint32_t pl_tr_arch_assembly_features(void);

#ifdef __cplusplus
}
#endif

#endif
