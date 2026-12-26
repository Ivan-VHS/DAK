#include "duck_cpu.h"

#include <stddef.h>

#if defined(_MSC_VER) && defined(_M_X64)
#include <intrin.h>
#endif

static void clear_info(duck_cpu_info *info)
{
    size_t index;
    unsigned char *bytes = (unsigned char *)info;
    for (index = 0u; index < sizeof(*info); ++index) bytes[index] = 0u;
}

static void store_u32_le(char *destination, uint32_t value)
{
    destination[0] = (char)(value & UINT32_C(0xff));
    destination[1] = (char)((value >> 8u) & UINT32_C(0xff));
    destination[2] = (char)((value >> 16u) & UINT32_C(0xff));
    destination[3] = (char)((value >> 24u) & UINT32_C(0xff));
}

static int cpuid_query(
    uint32_t leaf, uint32_t subleaf,
    uint32_t *eax, uint32_t *ebx, uint32_t *ecx, uint32_t *edx
)
{
#if defined(_MSC_VER) && defined(_M_X64)
    int registers[4];
    __cpuidex(registers, (int)leaf, (int)subleaf);
    *eax = (uint32_t)registers[0];
    *ebx = (uint32_t)registers[1];
    *ecx = (uint32_t)registers[2];
    *edx = (uint32_t)registers[3];
    return 1;
#elif (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
    __asm__ volatile (
        "cpuid"
        : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
        : "a"(leaf), "c"(subleaf)
    );
    return 1;
#else
    (void)leaf; (void)subleaf;
    (void)eax; (void)ebx; (void)ecx; (void)edx;
    return 0;
#endif
}

static void set_feature(uint64_t *features, uint32_t present, uint32_t bit, uint64_t flag)
{
    if ((present & (UINT32_C(1) << bit)) != 0u) *features |= flag;
}

static void decode_basic_features(duck_cpu_info *info)
{
    uint32_t eax = 0u, ebx = 0u, ecx = 0u, edx = 0u;
    if (info->max_basic_leaf >= 1u && cpuid_query(1u, 0u, &eax, &ebx, &ecx, &edx)) {
        set_feature(&info->features, edx, 0u, DUCK_CPU_FEATURE_FPU);
        set_feature(&info->features, edx, 4u, DUCK_CPU_FEATURE_TSC);
        set_feature(&info->features, edx, 5u, DUCK_CPU_FEATURE_MSR);
        set_feature(&info->features, edx, 6u, DUCK_CPU_FEATURE_PAE);
        set_feature(&info->features, edx, 9u, DUCK_CPU_FEATURE_APIC);
        set_feature(&info->features, edx, 26u, DUCK_CPU_FEATURE_SSE2);
        set_feature(&info->features, ecx, 19u, DUCK_CPU_FEATURE_SSE4_1);
        set_feature(&info->features, ecx, 20u, DUCK_CPU_FEATURE_SSE4_2);
        set_feature(&info->features, ecx, 26u, DUCK_CPU_FEATURE_XSAVE);
        set_feature(&info->features, ecx, 27u, DUCK_CPU_FEATURE_OSXSAVE);
        set_feature(&info->features, ecx, 28u, DUCK_CPU_FEATURE_AVX);
        set_feature(&info->features, ecx, 25u, DUCK_CPU_FEATURE_AES);
        set_feature(&info->features, ecx, 21u, DUCK_CPU_FEATURE_X2APIC);

        {
            const uint32_t base_family = (eax >> 8u) & 0x0fu;
            const uint32_t base_model = (eax >> 4u) & 0x0fu;
            const uint32_t extended_family = (eax >> 20u) & 0xffu;
            const uint32_t extended_model = (eax >> 16u) & 0x0fu;
            info->stepping = eax & 0x0fu;
            info->family = base_family;
            if (base_family == 0x0fu) info->family += extended_family;
            info->model = base_model;
            if (base_family == 0x06u || base_family == 0x0fu)
                info->model |= extended_model << 4u;
        }
    }

    if (info->max_basic_leaf >= 7u && cpuid_query(7u, 0u, &eax, &ebx, &ecx, &edx)) {
        set_feature(&info->features, ebx, 0u, DUCK_CPU_FEATURE_FSGSBASE);
        set_feature(&info->features, ebx, 3u, DUCK_CPU_FEATURE_BMI1);
        set_feature(&info->features, ebx, 5u, DUCK_CPU_FEATURE_AVX2);
        set_feature(&info->features, ebx, 7u, DUCK_CPU_FEATURE_SMEP);
        set_feature(&info->features, ebx, 8u, DUCK_CPU_FEATURE_BMI2);
        set_feature(&info->features, ebx, 10u, DUCK_CPU_FEATURE_INVPCID);
        set_feature(&info->features, ebx, 18u, DUCK_CPU_FEATURE_RDSEED);
        set_feature(&info->features, ebx, 20u, DUCK_CPU_FEATURE_SMAP);
        set_feature(&info->features, ebx, 23u, DUCK_CPU_FEATURE_CLFLUSHOPT);
        set_feature(&info->features, ebx, 24u, DUCK_CPU_FEATURE_CLWB);
        set_feature(&info->features, ebx, 29u, DUCK_CPU_FEATURE_SHA);
    }
}

static void decode_extended_features(duck_cpu_info *info)
{
    uint32_t eax = 0u, ebx = 0u, ecx = 0u, edx = 0u;
    if (info->max_extended_leaf >= UINT32_C(0x80000001) &&
        cpuid_query(UINT32_C(0x80000001), 0u, &eax, &ebx, &ecx, &edx)) {
        set_feature(&info->features, edx, 11u, DUCK_CPU_FEATURE_SYSCALL);
        set_feature(&info->features, edx, 20u, DUCK_CPU_FEATURE_NX);
        set_feature(&info->features, edx, 26u, DUCK_CPU_FEATURE_1G_PAGES);
        set_feature(&info->features, edx, 27u, DUCK_CPU_FEATURE_RDTSCP);
        set_feature(&info->features, edx, 29u, DUCK_CPU_FEATURE_LONG_MODE);
    }
    if (info->max_extended_leaf >= UINT32_C(0x80000007) &&
        cpuid_query(UINT32_C(0x80000007), 0u, &eax, &ebx, &ecx, &edx)) {
        set_feature(&info->features, edx, 8u, DUCK_CPU_FEATURE_INVARIANT_TSC);
    }
    if (info->max_extended_leaf >= UINT32_C(0x80000004)) {
        char *brand = info->brand;
        uint32_t leaf;
        for (leaf = UINT32_C(0x80000002); leaf <= UINT32_C(0x80000004); ++leaf) {
            if (!cpuid_query(leaf, 0u, &eax, &ebx, &ecx, &edx)) break;
            store_u32_le(brand, eax); brand += 4;
            store_u32_le(brand, ebx); brand += 4;
            store_u32_le(brand, ecx); brand += 4;
            store_u32_le(brand, edx); brand += 4;
        }
        info->brand[DUCK_CPU_BRAND_BYTES - 1u] = '\0';
    }
}

duck_cpu_status duck_cpu_probe(duck_cpu_info *info)
{
    uint32_t eax = 0u, ebx = 0u, ecx = 0u, edx = 0u;
    if (info == NULL) return DUCK_CPU_INVALID_ARGUMENT;
    clear_info(info);
    if (!cpuid_query(0u, 0u, &eax, &ebx, &ecx, &edx))
        return DUCK_CPU_UNSUPPORTED_ARCH;
    info->max_basic_leaf = eax;
    store_u32_le(info->vendor, ebx);
    store_u32_le(info->vendor + 4, edx);
    store_u32_le(info->vendor + 8, ecx);
    info->vendor[DUCK_CPU_VENDOR_BYTES - 1u] = '\0';

    if (cpuid_query(UINT32_C(0x80000000), 0u, &eax, &ebx, &ecx, &edx))
        info->max_extended_leaf = eax;
    decode_basic_features(info);
    decode_extended_features(info);
    return DUCK_CPU_OK;
}

int duck_cpu_has(const duck_cpu_info *info, uint64_t required_features)
{
    return info != NULL && (info->features & required_features) == required_features;
}

const char *duck_cpu_status_name(duck_cpu_status status)
{
    switch (status) {
    case DUCK_CPU_OK: return "ok";
    case DUCK_CPU_INVALID_ARGUMENT: return "invalid argument";
    case DUCK_CPU_UNSUPPORTED_ARCH: return "unsupported architecture";
    case DUCK_CPU_QUERY_FAILED: return "CPUID query failed";
    default: return "unknown CPU status";
    }
}
