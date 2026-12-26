#ifndef DAK_GRAPHICS_GPU_FAULT_GUARD_H
#define DAK_GRAPHICS_GPU_FAULT_GUARD_H

#include "dak/graphics/gpu_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GPU_FAULT_GUARD_ABI_VERSION 1U
#define DAK_GPU_FAULT_GUARD_MAX_QUEUE_RESET_ATTEMPTS 3U
#define DAK_GPU_FAULT_GUARD_ANY_QUEUE UINT32_MAX

typedef enum DakGpuFaultReason {
    DAK_GPU_FAULT_QUEUE_TIMEOUT = 1,
    DAK_GPU_FAULT_CONTEXT_LOST,
    DAK_GPU_FAULT_DEVICE_REMOVED,
    DAK_GPU_FAULT_MEMORY_FAULT,
    DAK_GPU_FAULT_DRIVER_FAILURE,
    DAK_GPU_FAULT_UNKNOWN
} DakGpuFaultReason;

typedef enum DakGpuFaultGuardStage {
    DAK_GPU_FAULT_GUARD_IDLE = 0,
    DAK_GPU_FAULT_GUARD_QUIESCE,
    DAK_GPU_FAULT_GUARD_RESET_QUEUE,
    DAK_GPU_FAULT_GUARD_REBUILD_CONTEXT,
    DAK_GPU_FAULT_GUARD_RESET_DEVICE,
    DAK_GPU_FAULT_GUARD_INVALIDATE_RESOURCES,
    DAK_GPU_FAULT_GUARD_RESUME,
    DAK_GPU_FAULT_GUARD_COMPLETE,
    DAK_GPU_FAULT_GUARD_FAILED
} DakGpuFaultGuardStage;

typedef enum DakGpuFaultGuardResult {
    DAK_GPU_FAULT_GUARD_OK = 0,
    DAK_GPU_FAULT_GUARD_IN_PROGRESS = 1,
    DAK_GPU_FAULT_GUARD_INVALID_ARGUMENT = -1,
    DAK_GPU_FAULT_GUARD_INVALID_STATE = -2,
    DAK_GPU_FAULT_GUARD_BACKEND_ERROR = -3,
    DAK_GPU_FAULT_GUARD_UNSUPPORTED = -4,
    DAK_GPU_FAULT_GUARD_CAPABILITY_DENIED = -5
} DakGpuFaultGuardResult;

typedef struct DakGpuFaultEventV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t event_id;
    uint64_t timestamp_ns;
    uint32_t device_id;
    uint32_t context_id;
    uint32_t queue_id;
    DakGpuFaultReason reason;
    DakGpuStatus backend_status;
} DakGpuFaultEventV1;

typedef struct DakGpuFaultGuardPolicyV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t max_queue_reset_attempts;
    bool allow_device_reset;
} DakGpuFaultGuardPolicyV1;

typedef struct DakGpuFaultGuardOpsV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    DakGpuStatus (*quiesce)(void *user_data, const DakGpuFaultEventV1 *fault);
    DakGpuStatus (*reset_queue)(void *user_data, uint32_t queue_id);
    DakGpuStatus (*rebuild_context)(void *user_data, uint32_t context_id);
    DakGpuStatus (*reset_device)(void *user_data);
    DakGpuStatus (*resume)(void *user_data);
    void (*resource_lost)(void *user_data, uint32_t resource_id, uint32_t generation);
} DakGpuFaultGuardOpsV1;

typedef struct DakGpuFaultGuard {
    uint32_t abi_version;
    uint32_t struct_size;
    DakGpuRuntime *runtime;
    DakGpuFaultGuardOpsV1 operations;
    DakGpuFaultGuardPolicyV1 policy;
    DakGpuFaultEventV1 fault;
    void *user_data;
    DakGpuFaultGuardStage stage;
    DakGpuFaultGuardResult terminal_result;
    DakGpuStatus last_backend_status;
    uint32_t queue_reset_attempts;
    uint32_t resource_scan_index;
    uint32_t invalidated_resource_count;
    bool initialized;
    bool device_reset_used;
} DakGpuFaultGuard;

/*
 * Call only from a serialized supervisor/worker context, never from an ISR.
 * Each step runs at most one driver or resource-notification callback.
 * The controller owns no memory and never sleeps, allocates, or touches MMIO.
 */
DakGpuFaultGuardResult dak_gpu_fault_guard_init(
    DakGpuFaultGuard *guard, DakGpuRuntime *runtime,
    const DakGpuFaultGuardOpsV1 *operations,
    const DakGpuFaultGuardPolicyV1 *policy, void *user_data);

DakGpuFaultGuardResult dak_gpu_fault_guard_begin(
    DakGpuFaultGuard *guard, const DakGpuFaultEventV1 *fault);

/* IN_PROGRESS means schedule another worker step; do not busy-wait in a kernel path. */
DakGpuFaultGuardResult dak_gpu_fault_guard_step(DakGpuFaultGuard *guard);

const char *dak_gpu_fault_guard_stage_name(DakGpuFaultGuardStage stage);
const char *dak_gpu_fault_guard_result_name(DakGpuFaultGuardResult result);

#ifdef __cplusplus
}
#endif

#endif
