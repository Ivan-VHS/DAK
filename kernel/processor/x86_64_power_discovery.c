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

static int vendor_matches(
    const char vendor[13],
    const char expected[13]
) {
    for (size_t i = 0U; i < 13U; ++i) {
        if (vendor[i] != expected[i]) return 0;
    }
    return 1;
}

DakProcessorStatus dak_x86_64_power_discover(
    DakProcessorPowerRuntime *runtime
) {
    if (runtime == NULL) return DAK_PROCESSOR_INVALID_ARGUMENT;

#if defined(DAK_X86_CPUID_AVAILABLE)
    uint32_t max_basic_leaf = 0U;
    uint32_t ebx = 0U;
    uint32_t ecx = 0U;
    uint32_t edx = 0U;
    x86_cpuid(0U, 0U, &max_basic_leaf, &ebx, &ecx, &edx);

    char vendor[13];
    for (uint32_t i = 0U; i < 4U; ++i) {
        vendor[i] = (char)((ebx >> (i * 8U)) & 0xffU);
        vendor[4U + i] = (char)((edx >> (i * 8U)) & 0xffU);
        vendor[8U + i] = (char)((ecx >> (i * 8U)) & 0xffU);
    }
    vendor[12] = '\0';

    uint32_t frequency_features = 0U;
    uint32_t thermal_features = 0U;

    if (vendor_matches(vendor, "GenuineIntel")) {
        if (max_basic_leaf >= 6U) {
            uint32_t leaf6_eax = 0U;
            x86_cpuid(6U, 0U, &leaf6_eax, &ebx, &ecx, &edx);

            if ((leaf6_eax & (UINT32_C(1) << 0U)) != 0U)
                thermal_features |= DAK_POWER_FEATURE_DIGITAL_THERMAL_SENSOR;
            if ((leaf6_eax & (UINT32_C(1) << 1U)) != 0U)
                thermal_features |= DAK_POWER_FEATURE_TURBO_BOOST;
            if ((leaf6_eax & (UINT32_C(1) << 6U)) != 0U)
                thermal_features |= DAK_POWER_FEATURE_PACKAGE_THERMAL_MANAGEMENT;
            if ((leaf6_eax & (UINT32_C(1) << 7U)) != 0U) {
                frequency_features |= DAK_POWER_FEATURE_HWP;
                thermal_features |= DAK_POWER_FEATURE_HWP;
            }
            if ((leaf6_eax & (UINT32_C(1) << 8U)) != 0U)
                frequency_features |= DAK_POWER_FEATURE_HWP_NOTIFICATION;
            if ((leaf6_eax & (UINT32_C(1) << 9U)) != 0U)
                frequency_features |= DAK_POWER_FEATURE_HWP_ACTIVITY_WINDOW;
            if ((leaf6_eax & (UINT32_C(1) << 10U)) != 0U)
                frequency_features |= DAK_POWER_FEATURE_HWP_ENERGY_PREFERENCE;
            if ((leaf6_eax & (UINT32_C(1) << 11U)) != 0U)
                frequency_features |= DAK_POWER_FEATURE_HWP_PACKAGE_REQUEST;
        }
    } else if (vendor_matches(vendor, "AuthenticAMD")) {
        uint32_t max_extended_leaf = 0U;
        x86_cpuid(UINT32_C(0x80000000), 0U,
                  &max_extended_leaf, &ebx, &ecx, &edx);
        if (max_extended_leaf >= UINT32_C(0x80000007)) {
            uint32_t power_edx = 0U;
            x86_cpuid(UINT32_C(0x80000007), 0U,
                      &ebx, &ecx, &power_edx, &edx);
            /* AMD Fn8000_0007 reports advanced power-management features in EDX. */
            if ((edx & (UINT32_C(1) << 0U)) != 0U)
                thermal_features |= DAK_POWER_FEATURE_DIGITAL_THERMAL_SENSOR;
            if ((edx & (UINT32_C(1) << 3U)) != 0U)
                thermal_features |= DAK_POWER_FEATURE_THERMAL_TRIP;
            if ((edx & (UINT32_C(1) << 4U)) != 0U)
                thermal_features |= DAK_POWER_FEATURE_AMD_HARDWARE_THERMAL;
            if ((edx & (UINT32_C(1) << 5U)) != 0U)
                thermal_features |= DAK_POWER_FEATURE_AMD_SOFTWARE_THERMAL;
            if ((edx & (UINT32_C(1) << 7U)) != 0U)
                frequency_features |= DAK_POWER_FEATURE_AMD_HARDWARE_PSTATE;
            if ((edx & (UINT32_C(1) << 9U)) != 0U)
                frequency_features |= DAK_POWER_FEATURE_AMD_CORE_PERFORMANCE_BOOST;
        }
    }

    DakProcessorStatus status = dak_processor_power_register_discovered(
        runtime,
        DAK_POWER_ADAPTER_ID_X86_64_FREQUENCY,
        DAK_POWER_ADAPTER_FREQUENCY,
        frequency_features
    );
    if (status != DAK_PROCESSOR_OK) return status;

    return dak_processor_power_register_discovered(
        runtime,
        DAK_POWER_ADAPTER_ID_X86_64_THERMAL,
        DAK_POWER_ADAPTER_THERMAL,
        thermal_features
    );
#else
    (void)runtime;
    return DAK_PROCESSOR_UNSUPPORTED;
#endif
}
