#include "dak/graphics/gpu_fault_guard.h"

#include <string.h>

static bool fault_reason_valid(DakGpuFaultReason reason)
{
    return reason >= DAK_GPU_FAULT_QUEUE_TIMEOUT &&
        reason <= DAK_GPU_FAULT_UNKNOWN;
}

static bool policy_valid(const DakGpuFaultGuardPolicyV1 *policy)
{
    return policy != NULL &&
        policy->abi_version == DAK_GPU_FAULT_GUARD_ABI_VERSION &&
        policy->struct_size == (uint32_t)sizeof(*policy) &&
        policy->max_queue_reset_attempts > 0U &&
        policy->max_queue_reset_attempts <= DAK_GPU_FAULT_GUARD_MAX_QUEUE_RESET_ATTEMPTS;
}

static bool operations_valid(const DakGpuFaultGuardOpsV1 *operations)
{
    return operations != NULL &&
        operations->abi_version == DAK_GPU_FAULT_GUARD_ABI_VERSION &&
        operations->struct_size == (uint32_t)sizeof(*operations) &&
        operations->quiesce != NULL &&
        operations->resume != NULL;
}

static bool fault_valid(const DakGpuFaultGuard *guard, const DakGpuFaultEventV1 *fault)
{
    if (guard == NULL || fault == NULL ||
        fault->abi_version != DAK_GPU_FAULT_GUARD_ABI_VERSION ||
        fault->struct_size != (uint32_t)sizeof(*fault) ||
        fault->event_id == 0U || fault->timestamp_ns == 0U ||
        !fault_reason_valid(fault->reason)) {
        return false;
    }
    if (fault->device_id != 0U &&
        fault->device_id != guard->runtime->device.device_id) {
        return false;
    }
    return fault->queue_id == DAK_GPU_FAULT_GUARD_ANY_QUEUE ||
        fault->queue_id < guard->runtime->device.queue_count;
}

static DakGpuFaultGuardResult fail_guard(
    DakGpuFaultGuard *guard, DakGpuFaultGuardResult result, DakGpuStatus backend_status)
{
    guard->last_backend_status = backend_status;
    guard->terminal_result = result;
    guard->stage = DAK_GPU_FAULT_GUARD_FAILED;
    guard->runtime->device_lost = true;
    return result;
}

DakGpuFaultGuardResult dak_gpu_fault_guard_init(
    DakGpuFaultGuard *guard, DakGpuRuntime *runtime,
    const DakGpuFaultGuardOpsV1 *operations,
    const DakGpuFaultGuardPolicyV1 *policy, void *user_data)
{
    if (guard == NULL || runtime == NULL || !runtime->initialized ||
        !operations_valid(operations) || !policy_valid(policy)) {
        return DAK_GPU_FAULT_GUARD_INVALID_ARGUMENT;
    }
    (void)memset(guard, 0, sizeof(*guard));
    guard->abi_version = DAK_GPU_FAULT_GUARD_ABI_VERSION;
    guard->struct_size = (uint32_t)sizeof(*guard);
    guard->runtime = runtime;
    guard->operations = *operations;
    guard->policy = *policy;
    guard->user_data = user_data;
    guard->stage = DAK_GPU_FAULT_GUARD_IDLE;
    guard->terminal_result = DAK_GPU_FAULT_GUARD_INVALID_STATE;
    guard->initialized = true;
    return DAK_GPU_FAULT_GUARD_OK;
}

DakGpuFaultGuardResult dak_gpu_fault_guard_begin(
    DakGpuFaultGuard *guard, const DakGpuFaultEventV1 *fault)
{
    if (guard == NULL || !guard->initialized || !fault_valid(guard, fault)) {
        return DAK_GPU_FAULT_GUARD_INVALID_ARGUMENT;
    }
    if (guard->stage != DAK_GPU_FAULT_GUARD_IDLE &&
        guard->stage != DAK_GPU_FAULT_GUARD_COMPLETE &&
        guard->stage != DAK_GPU_FAULT_GUARD_FAILED) {
        return DAK_GPU_FAULT_GUARD_INVALID_STATE;
    }

    guard->fault = *fault;
    guard->queue_reset_attempts = 0U;
    guard->resource_scan_index = 0U;
    guard->invalidated_resource_count = 0U;
    guard->device_reset_used = false;
    guard->last_backend_status = DAK_GPU_OK;
    guard->terminal_result = DAK_GPU_FAULT_GUARD_IN_PROGRESS;
    guard->runtime->device_lost = true;
    guard->stage = DAK_GPU_FAULT_GUARD_QUIESCE;
    return DAK_GPU_FAULT_GUARD_IN_PROGRESS;
}

static void fallback_to_device_reset(DakGpuFaultGuard *guard)
{
    guard->stage = DAK_GPU_FAULT_GUARD_RESET_DEVICE;
}

DakGpuFaultGuardResult dak_gpu_fault_guard_step(DakGpuFaultGuard *guard)
{
    DakGpuStatus status;

    if (guard == NULL || !guard->initialized || guard->runtime == NULL) {
        return DAK_GPU_FAULT_GUARD_INVALID_ARGUMENT;
    }

    switch (guard->stage) {
        case DAK_GPU_FAULT_GUARD_QUIESCE:
            status = guard->operations.quiesce(guard->user_data, &guard->fault);
            if (status != DAK_GPU_OK) {
                return fail_guard(guard, DAK_GPU_FAULT_GUARD_BACKEND_ERROR, status);
            }
            if (guard->fault.reason == DAK_GPU_FAULT_QUEUE_TIMEOUT &&
                guard->fault.queue_id != DAK_GPU_FAULT_GUARD_ANY_QUEUE &&
                guard->operations.reset_queue != NULL) {
                guard->stage = DAK_GPU_FAULT_GUARD_RESET_QUEUE;
            } else if (guard->fault.reason == DAK_GPU_FAULT_CONTEXT_LOST &&
                       guard->fault.context_id != 0U &&
                       guard->operations.rebuild_context != NULL) {
                guard->stage = DAK_GPU_FAULT_GUARD_REBUILD_CONTEXT;
            } else {
                fallback_to_device_reset(guard);
            }
            return DAK_GPU_FAULT_GUARD_IN_PROGRESS;

        case DAK_GPU_FAULT_GUARD_RESET_QUEUE:
            ++guard->queue_reset_attempts;
            status = guard->operations.reset_queue(
                guard->user_data, guard->fault.queue_id);
            guard->last_backend_status = status;
            if (status == DAK_GPU_OK) {
                if (guard->fault.context_id == 0U) {
                    guard->stage = DAK_GPU_FAULT_GUARD_RESUME;
                } else if (guard->operations.rebuild_context != NULL) {
                    guard->stage = DAK_GPU_FAULT_GUARD_REBUILD_CONTEXT;
                } else {
                    fallback_to_device_reset(guard);
                }
                return DAK_GPU_FAULT_GUARD_IN_PROGRESS;
            }
            if (guard->queue_reset_attempts < guard->policy.max_queue_reset_attempts) {
                return DAK_GPU_FAULT_GUARD_IN_PROGRESS;
            }
            fallback_to_device_reset(guard);
            return DAK_GPU_FAULT_GUARD_IN_PROGRESS;

        case DAK_GPU_FAULT_GUARD_REBUILD_CONTEXT:
            status = guard->operations.rebuild_context(
                guard->user_data, guard->fault.context_id);
            guard->last_backend_status = status;
            if (status == DAK_GPU_OK) {
                guard->stage = DAK_GPU_FAULT_GUARD_RESUME;
            } else {
                fallback_to_device_reset(guard);
            }
            return DAK_GPU_FAULT_GUARD_IN_PROGRESS;

        case DAK_GPU_FAULT_GUARD_RESET_DEVICE:
            if (!guard->policy.allow_device_reset ||
                !guard->runtime->device.capabilities_verified ||
                (guard->runtime->device.feature_bits &
                 DAK_GPU_FEATURE_DEVICE_REMOVED_RECOVERY) == 0U) {
                return fail_guard(
                    guard, DAK_GPU_FAULT_GUARD_CAPABILITY_DENIED,
                    DAK_GPU_CAPABILITY_DENIED);
            }
            if (guard->operations.reset_device != NULL) {
                status = guard->operations.reset_device(guard->user_data);
            } else if (guard->runtime->operations.recover != NULL) {
                status = guard->runtime->operations.recover(
                    guard->runtime->backend_user_data);
            } else {
                return fail_guard(
                    guard, DAK_GPU_FAULT_GUARD_UNSUPPORTED, DAK_GPU_UNSUPPORTED);
            }
            guard->last_backend_status = status;
            if (status != DAK_GPU_OK) {
                return fail_guard(guard, DAK_GPU_FAULT_GUARD_BACKEND_ERROR, status);
            }
            guard->device_reset_used = true;
            guard->resource_scan_index = 0U;
            guard->stage = DAK_GPU_FAULT_GUARD_INVALIDATE_RESOURCES;
            return DAK_GPU_FAULT_GUARD_IN_PROGRESS;

        case DAK_GPU_FAULT_GUARD_INVALIDATE_RESOURCES:
            while (guard->resource_scan_index < DAK_GPU_MAX_RESOURCES) {
                DakGpuResource *resource =
                    &guard->runtime->resources[guard->resource_scan_index++];
                if (!resource->alive) {
                    continue;
                }
                if (guard->operations.resource_lost != NULL) {
                    guard->operations.resource_lost(
                        guard->user_data, resource->resource_id, resource->generation);
                }
                (void)memset(resource, 0, sizeof(*resource));
                ++guard->invalidated_resource_count;
                return DAK_GPU_FAULT_GUARD_IN_PROGRESS;
            }
            guard->runtime->last_submitted_fence = 0U;
            guard->stage = DAK_GPU_FAULT_GUARD_RESUME;
            return DAK_GPU_FAULT_GUARD_IN_PROGRESS;

        case DAK_GPU_FAULT_GUARD_RESUME:
            status = guard->operations.resume(guard->user_data);
            guard->last_backend_status = status;
            if (status != DAK_GPU_OK) {
                return fail_guard(guard, DAK_GPU_FAULT_GUARD_BACKEND_ERROR, status);
            }
            guard->runtime->device_lost = false;
            guard->stage = DAK_GPU_FAULT_GUARD_COMPLETE;
            guard->terminal_result = DAK_GPU_FAULT_GUARD_OK;
            return DAK_GPU_FAULT_GUARD_OK;

        case DAK_GPU_FAULT_GUARD_COMPLETE:
            return DAK_GPU_FAULT_GUARD_OK;

        case DAK_GPU_FAULT_GUARD_FAILED:
            return guard->terminal_result;

        case DAK_GPU_FAULT_GUARD_IDLE:
        default:
            return DAK_GPU_FAULT_GUARD_INVALID_STATE;
    }
}

const char *dak_gpu_fault_guard_stage_name(DakGpuFaultGuardStage stage)
{
    switch (stage) {
        case DAK_GPU_FAULT_GUARD_IDLE: return "idle";
        case DAK_GPU_FAULT_GUARD_QUIESCE: return "quiesce";
        case DAK_GPU_FAULT_GUARD_RESET_QUEUE: return "reset-queue";
        case DAK_GPU_FAULT_GUARD_REBUILD_CONTEXT: return "rebuild-context";
        case DAK_GPU_FAULT_GUARD_RESET_DEVICE: return "reset-device";
        case DAK_GPU_FAULT_GUARD_INVALIDATE_RESOURCES: return "invalidate-resources";
        case DAK_GPU_FAULT_GUARD_RESUME: return "resume";
        case DAK_GPU_FAULT_GUARD_COMPLETE: return "complete";
        case DAK_GPU_FAULT_GUARD_FAILED: return "failed";
        default: return "unknown";
    }
}

const char *dak_gpu_fault_guard_result_name(DakGpuFaultGuardResult result)
{
    switch (result) {
        case DAK_GPU_FAULT_GUARD_OK: return "ok";
        case DAK_GPU_FAULT_GUARD_IN_PROGRESS: return "in-progress";
        case DAK_GPU_FAULT_GUARD_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_GPU_FAULT_GUARD_INVALID_STATE: return "invalid-state";
        case DAK_GPU_FAULT_GUARD_BACKEND_ERROR: return "backend-error";
        case DAK_GPU_FAULT_GUARD_UNSUPPORTED: return "unsupported";
        case DAK_GPU_FAULT_GUARD_CAPABILITY_DENIED: return "capability-denied";
        default: return "unknown";
    }
}
