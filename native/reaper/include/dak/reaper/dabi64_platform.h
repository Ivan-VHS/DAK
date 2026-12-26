#ifndef DAK_REAPER_DABI64_PLATFORM_H
#define DAK_REAPER_DABI64_PLATFORM_H

#include "dak/platform/platform.h"
#include "dak/reaper/dabi64.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DABI64_PLATFORM_MODULE_ABI 1u
#define DAK_DABI64_PLATFORM_ARGUMENT_COUNT 3u
#define DAK_DABI64_PLATFORM_RESULT_I64_COUNT 12u

/*
 * Installed by the kernel-owned DABI64 syscall dispatcher for one invocation.
 * The authority contains the authenticated current task and its process-owned
 * capability handles. The provider set contains kernel-owned read-only views.
 * This context must never be copied from a user payload.
 */
typedef struct DakDabi64PlatformCallV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    const DakPlatformAuthorityV1 *authority;
    const DakPlatformProvidersV1 *providers;
} DakDabi64PlatformCallV1;

DAK_DABI64_EXPORT const DakDabi64ModuleV1 *dak_dabi64_platform_module_v1(void);

#ifdef __cplusplus
}
#endif

#endif
