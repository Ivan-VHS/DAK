#ifndef DAK_REAPER_SYSTEM_PROGRAM_CATALOG_H
#define DAK_REAPER_SYSTEM_PROGRAM_CATALOG_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_PROGRAM_CATALOG_ABI 1U
#define DAK_SYSTEM_PROGRAM_COUNT 563U
#define DAK_SYSTEM_PROGRAM_EFFECT_READ      (UINT32_C(1) << 0)
#define DAK_SYSTEM_PROGRAM_EFFECT_WRITE     (UINT32_C(1) << 1)
#define DAK_SYSTEM_PROGRAM_EFFECT_PROCESS   (UINT32_C(1) << 2)
#define DAK_SYSTEM_PROGRAM_EFFECT_DEVICE    (UINT32_C(1) << 3)
#define DAK_SYSTEM_PROGRAM_EFFECT_NETWORK   (UINT32_C(1) << 4)
#define DAK_SYSTEM_PROGRAM_EFFECT_POWER     (UINT32_C(1) << 5)
#define DAK_SYSTEM_PROGRAM_EFFECT_SECURITY  (UINT32_C(1) << 6)
#define DAK_SYSTEM_PROGRAM_EFFECT_PACKAGE   (UINT32_C(1) << 7)
#define DAK_SYSTEM_PROGRAM_EFFECT_MASK UINT32_C(0x000000ff)

#define DAK_SYSTEM_PROGRAM_ADAPTER_BOOT        (UINT64_C(1) << 0)
#define DAK_SYSTEM_PROGRAM_ADAPTER_PROCESS     (UINT64_C(1) << 1)
#define DAK_SYSTEM_PROGRAM_ADAPTER_MEMORY      (UINT64_C(1) << 2)
#define DAK_SYSTEM_PROGRAM_ADAPTER_STORAGE     (UINT64_C(1) << 3)
#define DAK_SYSTEM_PROGRAM_ADAPTER_FILESYSTEM  (UINT64_C(1) << 4)
#define DAK_SYSTEM_PROGRAM_ADAPTER_NETWORK     (UINT64_C(1) << 5)
#define DAK_SYSTEM_PROGRAM_ADAPTER_SECURITY    (UINT64_C(1) << 6)
#define DAK_SYSTEM_PROGRAM_ADAPTER_IDENTITY    (UINT64_C(1) << 7)
#define DAK_SYSTEM_PROGRAM_ADAPTER_DEVICE      (UINT64_C(1) << 8)
#define DAK_SYSTEM_PROGRAM_ADAPTER_PACKAGE     (UINT64_C(1) << 9)
#define DAK_SYSTEM_PROGRAM_ADAPTER_SERVICE     (UINT64_C(1) << 10)
#define DAK_SYSTEM_PROGRAM_ADAPTER_JOURNAL     (UINT64_C(1) << 11)
#define DAK_SYSTEM_PROGRAM_ADAPTER_DESKTOP     (UINT64_C(1) << 12)
#define DAK_SYSTEM_PROGRAM_ADAPTER_POWER       (UINT64_C(1) << 13)
#define DAK_SYSTEM_PROGRAM_ADAPTER_MEDIA       (UINT64_C(1) << 14)
#define DAK_SYSTEM_PROGRAM_ADAPTER_RECOVERY    (UINT64_C(1) << 15)
#define DAK_SYSTEM_PROGRAM_ADAPTER_HYPERVISOR  (UINT64_C(1) << 16)
#define DAK_SYSTEM_PROGRAM_ADAPTER_TOOLCHAIN   (UINT64_C(1) << 17)
#define DAK_SYSTEM_PROGRAM_ADAPTER_LOCALE      (UINT64_C(1) << 18)
#define DAK_SYSTEM_PROGRAM_ADAPTER_MAINTENANCE (UINT64_C(1) << 19)
#define DAK_SYSTEM_PROGRAM_ADAPTER_PLATFORM    (UINT64_C(1) << 20)
#define DAK_SYSTEM_PROGRAM_ADAPTER_MASK ((UINT64_C(1) << 21) - UINT64_C(1))

#define DAK_SYSTEM_PROGRAM_PROFILE_HOSTED (UINT32_C(1) << 0)
#define DAK_SYSTEM_PROGRAM_PROFILE_SIMULATOR (UINT32_C(1) << 1)
#define DAK_SYSTEM_PROGRAM_PROFILE_MASK UINT32_C(0x00000003)

typedef enum {
    DAK_SYSTEM_PROGRAM_OK = 0,
    DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT,
    DAK_SYSTEM_PROGRAM_INVALID_ID,
    DAK_SYSTEM_PROGRAM_INVALID_POLICY,
    DAK_SYSTEM_PROGRAM_PROFILE_DENIED,
    DAK_SYSTEM_PROGRAM_EFFECT_DENIED,
    DAK_SYSTEM_PROGRAM_ADAPTER_UNAVAILABLE,
    DAK_SYSTEM_PROGRAM_NOT_INTEGRATED
} DakSystemProgramStatus;

typedef enum {
    DAK_SYSTEM_PROGRAM_MATURITY_SPECIFIED = 0,
    DAK_SYSTEM_PROGRAM_MATURITY_VALIDATORS_AVAILABLE = 1,
    DAK_SYSTEM_PROGRAM_MATURITY_INTEGRATED = 2
} DakSystemProgramMaturity;

typedef struct {
    const char *id;
    uint32_t required_effects;
    uint64_t required_adapters;
    uint32_t allowed_profiles;
    DakSystemProgramMaturity maturity;
} DakSystemProgramPolicy;

typedef struct {
    uint8_t authorized;
    uint8_t dispatchable;
    DakSystemProgramMaturity maturity;
} DakSystemProgramAdmission;

int dak_system_program_id_valid(const char *id);
DakSystemProgramStatus dak_system_program_policy_validate(const DakSystemProgramPolicy *policy);

/* Policy verdict only: this function never executes a syscall or provider action. */
DakSystemProgramStatus dak_system_program_admit(
    const DakSystemProgramPolicy *policy,
    uint32_t runtime_profile,
    uint32_t granted_effects,
    uint64_t available_adapters,
    DakSystemProgramAdmission *admission
);
const char *dak_system_program_status_name(DakSystemProgramStatus status);

#ifdef __cplusplus
}
#endif
#endif
