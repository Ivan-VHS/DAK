#ifndef DAK_GRAPHICS_DOUBLE_HYPER_H
#define DAK_GRAPHICS_DOUBLE_HYPER_H

#include "dak/graphics/gpu_runtime.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DH_ABI_VERSION 1U
#define DAK_DH_MAX_DEVICES 8U
#define DAK_DH_MAX_SLICES 2U
#define DAK_DH_MAX_WORK_UNITS UINT64_C(1000000000000)
#define DAK_DH_MAX_THROUGHPUT_UNITS UINT64_C(1000000)

typedef enum DakDhStatus {
    DAK_DH_OK = 0,
    DAK_DH_INVALID_ARGUMENT = -1,
    DAK_DH_ABI_MISMATCH = -2,
    DAK_DH_CAPABILITY_DENIED = -3,
    DAK_DH_CAPACITY = -4,
    DAK_DH_NOT_FOUND = -5,
    DAK_DH_DUPLICATE_DEVICE = -6,
    DAK_DH_CALLBACK_FAILED = -7,
    DAK_DH_CPU_FALLBACK_REQUIRED = -8
} DakDhStatus;

typedef enum DakDhMode {
    DAK_DH_MODE_NONE = 0,
    DAK_DH_MODE_SINGLE_GPU = 1,
    DAK_DH_MODE_DOUBLE_HYPER = 2,
    DAK_DH_MODE_CPU_FALLBACK = 3
} DakDhMode;

/*
 * Host-owned reference to an initialized GPU runtime.
 * Interop claims must come from a trusted, device-specific provider.
 */
typedef struct DakDhDeviceEndpoint {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t device_id;
    uint32_t interop_group;
    DakGpuRuntime *runtime;
    uint64_t measured_throughput_units;
    uint64_t usable_memory_bytes;
    bool provider_interop_verified;
    bool peer_memory_verified;
} DakDhDeviceEndpoint;

typedef struct DakDhOrchestrator {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t device_count;
    DakDhDeviceEndpoint devices[DAK_DH_MAX_DEVICES];
} DakDhOrchestrator;

typedef struct DakDhWorkload {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t total_work_units;
    uint64_t scratch_bytes_per_unit;
    uint64_t required_feature_bits;
    DakGpuQueueKind queue;
    bool independent_chunks;
    bool requires_peer_memory;
    bool allow_multi_gpu;
    bool allow_cpu_fallback;
} DakDhWorkload;

typedef struct DakDhSlice {
    uint32_t device_id;
    DakGpuQueueKind queue;
    uint64_t work_offset;
    uint64_t work_units;
    uint64_t scratch_bytes;
} DakDhSlice;

typedef struct DakDhPlan {
    uint32_t abi_version;
    uint32_t struct_size;
    DakDhMode mode;
    uint32_t slice_count;
    uint32_t device_count;
    bool cpu_fallback_required;
    uint64_t total_work_units;
    DakDhSlice slices[DAK_DH_MAX_SLICES];
} DakDhPlan;

typedef int (*DakDhSubmitSliceFn)(
    void *user_data,
    const DakDhDeviceEndpoint *device,
    const DakDhSlice *slice
);

typedef struct DakDhDispatchReport {
    uint32_t submitted_slices;
    uint32_t failed_slice_index;
    bool completion_is_provider_owned;
} DakDhDispatchReport;

/*
 * Capability-mask profile only. It does not emulate an ISA, driver,
 * firmware, shader compiler or unavailable hardware unit.
 * Generation ranks are vendor/profile-specific ordinals supplied by caller.
 */
typedef struct DakDhCompatProfile {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t source_device_id;
    uint32_t current_generation_rank;
    uint32_t target_generation_rank;
    uint32_t max_texture_dimension;
    uint32_t max_dispatch_groups[3];
    uint64_t feature_bits;
    uint64_t memory_limit_bytes;
    bool profile_only;
    bool allocates_memory;
} DakDhCompatProfile;

DakDhStatus dak_dh_init(DakDhOrchestrator *orchestrator);
DakDhStatus dak_dh_register_device(
    DakDhOrchestrator *orchestrator,
    const DakDhDeviceEndpoint *endpoint
);
DakDhStatus dak_dh_unregister_device(
    DakDhOrchestrator *orchestrator,
    uint32_t device_id
);
DakDhStatus dak_dh_plan_workload(
    const DakDhOrchestrator *orchestrator,
    const DakDhWorkload *workload,
    DakDhPlan *plan
);
DakDhStatus dak_dh_submit_plan(
    const DakDhOrchestrator *orchestrator,
    const DakDhPlan *plan,
    DakDhSubmitSliceFn submit_slice,
    void *user_data,
    DakDhDispatchReport *report
);
DakDhStatus dak_dh_make_compat_profile(
    const DakGpuDeviceInfo *source_device,
    uint32_t source_device_id,
    uint32_t current_generation_rank,
    uint32_t target_generation_rank,
    uint64_t target_feature_ceiling,
    uint64_t target_memory_ceiling_bytes,
    uint32_t target_texture_dimension,
    DakDhCompatProfile *profile
);
const char *dak_dh_status_name(DakDhStatus status);

#ifdef __cplusplus
}
#endif

#endif
