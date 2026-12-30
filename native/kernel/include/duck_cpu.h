#ifndef DUCK_CPU_H
#define DUCK_CPU_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_CPU_VENDOR_BYTES 13u
#define DUCK_CPU_BRAND_BYTES 49u

typedef enum duck_cpu_status {
    DUCK_CPU_OK = 0,
    DUCK_CPU_INVALID_ARGUMENT = 1,
    DUCK_CPU_UNSUPPORTED_ARCH = 2,
    DUCK_CPU_QUERY_FAILED = 3
} duck_cpu_status;

#define DUCK_CPU_FEATURE_FPU           (UINT64_C(1) << 0)
#define DUCK_CPU_FEATURE_TSC           (UINT64_C(1) << 1)
#define DUCK_CPU_FEATURE_MSR           (UINT64_C(1) << 2)
#define DUCK_CPU_FEATURE_PAE           (UINT64_C(1) << 3)
#define DUCK_CPU_FEATURE_APIC          (UINT64_C(1) << 4)
#define DUCK_CPU_FEATURE_SYSCALL       (UINT64_C(1) << 5)
#define DUCK_CPU_FEATURE_NX            (UINT64_C(1) << 6)
#define DUCK_CPU_FEATURE_LONG_MODE     (UINT64_C(1) << 7)
#define DUCK_CPU_FEATURE_SSE2          (UINT64_C(1) << 8)
#define DUCK_CPU_FEATURE_SSE4_1        (UINT64_C(1) << 9)
#define DUCK_CPU_FEATURE_SSE4_2        (UINT64_C(1) << 10)
#define DUCK_CPU_FEATURE_XSAVE         (UINT64_C(1) << 11)
#define DUCK_CPU_FEATURE_OSXSAVE       (UINT64_C(1) << 12)
#define DUCK_CPU_FEATURE_AVX           (UINT64_C(1) << 13)
#define DUCK_CPU_FEATURE_AVX2          (UINT64_C(1) << 14)
#define DUCK_CPU_FEATURE_AES           (UINT64_C(1) << 15)
#define DUCK_CPU_FEATURE_X2APIC        (UINT64_C(1) << 16)
#define DUCK_CPU_FEATURE_SMEP          (UINT64_C(1) << 17)
#define DUCK_CPU_FEATURE_SMAP          (UINT64_C(1) << 18)
#define DUCK_CPU_FEATURE_INVPCID       (UINT64_C(1) << 19)
#define DUCK_CPU_FEATURE_RDSEED        (UINT64_C(1) << 20)
#define DUCK_CPU_FEATURE_SHA           (UINT64_C(1) << 21)
#define DUCK_CPU_FEATURE_1G_PAGES      (UINT64_C(1) << 22)
#define DUCK_CPU_FEATURE_RDTSCP        (UINT64_C(1) << 23)
#define DUCK_CPU_FEATURE_INVARIANT_TSC (UINT64_C(1) << 24)
#define DUCK_CPU_FEATURE_FSGSBASE      (UINT64_C(1) << 25)
#define DUCK_CPU_FEATURE_BMI1          (UINT64_C(1) << 26)
#define DUCK_CPU_FEATURE_BMI2          (UINT64_C(1) << 27)
#define DUCK_CPU_FEATURE_CLFLUSHOPT    (UINT64_C(1) << 28)
#define DUCK_CPU_FEATURE_CLWB          (UINT64_C(1) << 29)

/* Snapshot of architectural CPUID data; no dynamic allocation is required. */
typedef struct duck_cpu_info {
    char vendor[DUCK_CPU_VENDOR_BYTES];
    char brand[DUCK_CPU_BRAND_BYTES];
    uint32_t max_basic_leaf;
    uint32_t max_extended_leaf;
    uint32_t family;
    uint32_t model;
    uint32_t stepping;
    uint64_t features;
} duck_cpu_info;

/* Safe to call from the early x86_64 kernel before enabling interrupts. */
duck_cpu_status duck_cpu_probe(duck_cpu_info *info);
int duck_cpu_has(const duck_cpu_info *info, uint64_t required_features);
const char *duck_cpu_status_name(duck_cpu_status status);

#ifdef __cplusplus
}
#endif

#endif
