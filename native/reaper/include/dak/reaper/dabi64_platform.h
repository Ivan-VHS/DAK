#ifndef DAK_REAPER_DABI64_PLATFORM_H
#define DAK_REAPER_DABI64_PLATFORM_H

#include "dak/platform/platform.h"
#include "dak/reaper/dabi64.h"
#include "dak/reaper/system.h"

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


typedef struct DakDabi64PlatformRequestV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t domain;
    uint32_t reserved;
    uint64_t request_id;
    uint64_t sequence;
} DakDabi64PlatformRequestV1;

/*
 * Trusted host-side bridge for the DAK System ABI operation. Keep
 * platform_call as the first member: the DABI64 module sees that same prefix
 * as its per-invocation host context. Allocator callbacks are delegated to
 * allocation_context and are never populated from the request payload.
 */
typedef struct DakDabi64PlatformSystemContextV1 {
    DakDabi64PlatformCallV1 platform_call;
    void *allocation_context;
    DakDabi64AllocateFn allocate;
    DakDabi64ReleaseFn release;
    DakDabi64LogFn log;
} DakDabi64PlatformSystemContextV1;

DAK_DABI64_EXPORT const DakDabi64ModuleV1 *dak_dabi64_platform_module_v1(void);
int dak_dabi64_platform_system_dispatch(
    void *context,
    DakSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
);

#ifdef __cplusplus
}
#endif

#endif
