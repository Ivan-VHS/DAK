#ifndef DAK_REAPER_PLATFORM_ADAPTER_H
#define DAK_REAPER_PLATFORM_ADAPTER_H

#include "dak/reaper/system.h"
#include "reaper/platform_runtime.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_REAPER_PLATFORM_ADAPTER_ABI_VERSION UINT32_C(1)

/*
 * Reuses DAK's existing capability-checked system ABI as the trusted host
 * dispatch for Reaper's existing platform runtime.
 *
 * Keep the DakSystemHost alive for the lifetime of this adapter. Pass this
 * adapter as the userdata argument to reaper_platform_init(), together with
 * dak_reaper_platform_adapter_v1_dispatch as the dispatch callback.
 *
 * The DAK host receives ReaperPlatformRequest as its input and
 * ReaperPlatformResponse as its output. It must set output_size to exactly
 * sizeof(ReaperPlatformResponse), keep the nested output pointer/capacity
 * unchanged, and never retain request, response, or nested payload pointers.
 *
 * Only operation pairs with an explicit semantic match are translated.
 * Unmapped operations fail closed with REAPER_PLATFORM_UNSUPPORTED_OPERATION.
 */
typedef struct DakReaperPlatformAdapterV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    const DakSystemHost *system_host;
} DakReaperPlatformAdapterV1;

DakSystemStatus dak_reaper_platform_adapter_v1_init(
    DakReaperPlatformAdapterV1 *adapter,
    const DakSystemHost *system_host,
    DakSystemError *error
);

ReaperPlatformStatus dak_reaper_platform_adapter_v1_dispatch(
    void *userdata,
    const ReaperPlatformRequest *request,
    ReaperPlatformResponse *response
);

#ifdef __cplusplus
}
#endif

#endif
