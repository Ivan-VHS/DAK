#include "x86_64_power_discovery.h"

#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
#include <intrin.h>
static void x86_cpuid(uint32_t leaf, uint32_t subleaf,
                      uint32_t *a, uint32_t *b,
                      uint32_t *c, uint32_t *d) {
    int registers[4] = {0, 0, 0, 0};
    __cpuidex(registers, (int)leaf, (int)subleaf);
    *a = (uint32_t)registers[0];
    *b = (uint32_t)registers[1];
    *c = (uint32_t)registers[2];
    *d = (uint32_t)registers[3];
}
#define DAK_X86_CPUID_AVAILABLE 1
#elif defined(__x86_64__) || defined(__i386__)
static void x86_cpuid(uint32_t leaf, uint32_t subleaf,
                      uint32_t *a, uint32_t *b,
                      uint32_t *c, uint32_t *d) {
    __asm__ volatile ("cpuid"
        : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d)
        : "a"(leaf), "c"(subleaf));
}
#define DAK_X86_CPUID_AVAILABLE 1
#endif

DakProcessorStatus dak_x86_64_power_discover(
    DakProcessorPowerRuntime *runtime
) {
    if (runtime == NULL) return DAK_PROCESSOR_INVALID_ARGUMENT;

#if defined(DAK_X86_CPUID_AVAILABLE)
    uint32_t max_leaf = 0U;
    uint32_t b = 0U;
    uint32_t c = 0U;
    uint32_t d = 0U;
    x86_cpuid(0U, 0U, &max_leaf, &b, &c, &d);

    uint32_t features = 0U;
    if (max_leaf >= 6U) {
        uint32_t leaf6_eax = 0U;
        x86_cpuid(6U, 0U, &leaf6_eax, &b, &c, &d);
        if ((leaf6_eax & (UINT32_C(1) << 0U)) != 0U)
            features |= DAK_POWER_FEATURE_DIGITAL_THERMAL_SENSOR;
        if ((leaf6_eax & (UINT32_C(1) << 1U)) != 0U)
            features |= DAK_POWER_FEATURE_TURBO_BOOST;
        if ((leaf6_eax & (UINT32_C(1) << 7U)) != 0U)
            features |= DAK_POWER_FEATURE_HWP;
        if ((leaf6_eax & (UINT32_C(1) << 8U)) != 0U)
            features |= DAK_POWER_FEATURE_HWP_NOTIFICATION;
        if ((leaf6_eax & (UINT32_C(1) << 9U)) != 0U)
            features |= DAK_POWER_FEATURE_HWP_ACTIVITY_WINDOW;
        if ((leaf6_eax & (UINT32_C(1) << 10U)) != 0U)
            features |= DAK_POWER_FEATURE_HWP_ENERGY_PREFERENCE;
        if ((leaf6_eax & (UINT32_C(1) << 11U)) != 0U)
            features |= DAK_POWER_FEATURE_HWP_PACKAGE_REQUEST;
    }

    DakProcessorStatus status = dak_processor_power_register_discovered(
        runtime,
        DAK_POWER_ADAPTER_ID_X86_64_FREQUENCY,
        DAK_POWER_ADAPTER_FREQUENCY,
        features & (DAK_POWER_FEATURE_HWP |
                    DAK_POWER_FEATURE_HWP_NOTIFICATION |
                    DAK_POWER_FEATURE_HWP_ACTIVITY_WINDOW |
                    DAK_POWER_FEATURE_HWP_ENERGY_PREFERENCE |
                    DAK_POWER_FEATURE_HWP_PACKAGE_REQUEST)
    );
    if (status != DAK_PROCESSOR_OK) return status;

    return dak_processor_power_register_discovered(
        runtime,
        DAK_POWER_ADAPTER_ID_X86_64_THERMAL,
        DAK_POWER_ADAPTER_THERMAL,
        features & (DAK_POWER_FEATURE_DIGITAL_THERMAL_SENSOR |
                    DAK_POWER_FEATURE_TURBO_BOOST |
                    DAK_POWER_FEATURE_HWP |
                    DAK_POWER_FEATURE_HWP_ENERGY_PREFERENCE)
    );
#else
    (void)runtime;
    return DAK_PROCESSOR_UNSUPPORTED;
#endif
}
