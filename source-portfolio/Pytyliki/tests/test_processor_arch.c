#include "processor_arch.h"

#include <assert.h>
#include <stdio.h>

#if defined(_MSC_VER) && defined(_M_X64)
#include <intrin.h>
#elif defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <cpuid.h>
#endif

static void check_cpuid_result(uint32_t signature, uint32_t initial_apic_id) {
#if defined(_MSC_VER) && defined(_M_X64)
    int registers[4] = {0, 0, 0, 0};
    __cpuidex(registers, 1, 0);
    assert(signature == (uint32_t)registers[0]);
    assert(initial_apic_id == ((uint32_t)registers[1] >> 24));
#elif defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    unsigned int eax = 0U;
    unsigned int ebx = 0U;
    unsigned int ecx = 0U;
    unsigned int edx = 0U;
    assert(__get_cpuid(1U, &eax, &ebx, &ecx, &edx) != 0);
    assert(signature == (uint32_t)eax);
    assert(initial_apic_id == ((uint32_t)ebx >> 24));
#else
    (void)signature;
    (void)initial_apic_id;
#endif
}

int main(void) {
    const uint32_t features = pl_tr_arch_assembly_features();
    const uint32_t expected_x86 =
        PL_TR_ARCH_FEATURE_CPUID | PL_TR_ARCH_FEATURE_CPU_RELAX;
    uint32_t signature = UINT32_C(0xAAAAAAAA);
    uint32_t apic_id = UINT32_C(0xBBBBBBBB);

    assert((features & ~(PL_TR_ARCH_FEATURE_CPUID |
                         PL_TR_ARCH_FEATURE_CPU_RELAX)) == 0U);

#if defined(_MSC_VER) && defined(_M_X64)
    assert((features & expected_x86) == expected_x86);
#elif defined(__x86_64__) && defined(__linux__) && \
      (defined(__GNUC__) || defined(__clang__))
    assert((features & expected_x86) == expected_x86);
#endif

    assert(pl_tr_arch_cpuid_leaf1(NULL, &apic_id) ==
           PL_TR_ARCH_INVALID_ARGUMENT);
    assert(apic_id == UINT32_C(0xBBBBBBBB));
    assert(pl_tr_arch_cpuid_leaf1(&signature, NULL) ==
           PL_TR_ARCH_INVALID_ARGUMENT);
    assert(signature == UINT32_C(0xAAAAAAAA));

    if ((features & PL_TR_ARCH_FEATURE_CPUID) != 0U) {
        assert(pl_tr_arch_cpuid_leaf1(&signature, &apic_id) == PL_TR_ARCH_OK);
        check_cpuid_result(signature, apic_id);
    } else {
        assert(pl_tr_arch_cpuid_leaf1(&signature, &apic_id) ==
               PL_TR_ARCH_UNSUPPORTED);
        assert(signature == 0U && apic_id == 0U);
    }

    for (unsigned index = 0U; index < 1024U; ++index) {
        pl_tr_arch_cpu_relax();
    }

    puts("processor Assembly bridge and capability tests passed");
    return 0;
}
