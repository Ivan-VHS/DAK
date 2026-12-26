#include "dak/graphics/gpu_fault_guard.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct MockBackend {
    uint64_t next_handle;
    uint32_t quiesce_calls;
    uint32_t queue_reset_calls;
    uint32_t context_rebuild_calls;
    uint32_t device_reset_calls;
    uint32_t resume_calls;
    uint32_t resource_lost_calls;
    bool queue_reset_fails;
    bool context_rebuild_fails;
    bool device_reset_fails;
    bool resume_fails;
} MockBackend;

static DakGpuStatus mock_create(void *data, const DakGpuResourceDesc *desc, uint64_t *handle)
{
    MockBackend *backend = (MockBackend *)data;
    assert(desc != NULL && handle != NULL);
    *handle = ++backend->next_handle;
    return DAK_GPU_OK;
}

static DakGpuStatus mock_destroy(void *data, uint64_t handle)
{
    (void)data;
    return handle != 0U ? DAK_GPU_OK : DAK_GPU_INVALID_ARGUMENT;
}

static DakGpuStatus mock_submit(void *data, const DakGpuCommandList *list, uint64_t *fence)
{
    (void)data;
    assert(list != NULL && fence != NULL);
    *fence = 1U;
    return DAK_GPU_OK;
}

static DakGpuStatus mock_wait(void *data, uint64_t fence)
{
    (void)data;
    return fence != 0U ? DAK_GPU_OK : DAK_GPU_INVALID_ARGUMENT;
}

static DakGpuStatus mock_legacy_recover(void *data)
{
    MockBackend *backend = (MockBackend *)data;
    ++backend->device_reset_calls;
    return backend->device_reset_fails ? DAK_GPU_BACKEND_ERROR : DAK_GPU_OK;
}

static DakGpuStatus mock_quiesce(void *data, const DakGpuFaultEventV1 *fault)
{
    MockBackend *backend = (MockBackend *)data;
    assert(fault != NULL && fault->event_id != 0U);
    ++backend->quiesce_calls;
    return DAK_GPU_OK;
}

static DakGpuStatus mock_reset_queue(void *data, uint32_t queue_id)
{
    MockBackend *backend = (MockBackend *)data;
    assert(queue_id == 1U);
    ++backend->queue_reset_calls;
    return backend->queue_reset_fails ? DAK_GPU_BACKEND_ERROR : DAK_GPU_OK;
}

static DakGpuStatus mock_rebuild_context(void *data, uint32_t context_id)
{
    MockBackend *backend = (MockBackend *)data;
    assert(context_id == 7U);
    ++backend->context_rebuild_calls;
    return backend->context_rebuild_fails ? DAK_GPU_BACKEND_ERROR : DAK_GPU_OK;
}

static DakGpuStatus mock_reset_device(void *data)
{
    MockBackend *backend = (MockBackend *)data;
    ++backend->device_reset_calls;
    return backend->device_reset_fails ? DAK_GPU_BACKEND_ERROR : DAK_GPU_OK;
}

static DakGpuStatus mock_resume(void *data)
{
    MockBackend *backend = (MockBackend *)data;
    ++backend->resume_calls;
    return backend->resume_fails ? DAK_GPU_BACKEND_ERROR : DAK_GPU_OK;
}

static void mock_resource_lost(void *data, uint32_t resource_id, uint32_t generation)
{
    MockBackend *backend = (MockBackend *)data;
    assert(resource_id != 0U && generation != 0U);
    ++backend->resource_lost_calls;
}

static DakGpuDeviceInfo make_device(void)
{
    DakGpuDeviceInfo device;
    (void)memset(&device, 0, sizeof(device));
    device.abi_version = DAK_GPU_ABI_VERSION;
    device.struct_size = (uint32_t)sizeof(device);
    device.backend = DAK_GPU_BACKEND_REFERENCE;
    device.vendor_id = 0x1234U;
    device.device_id = 0x5678U;
    device.queue_count = 3U;
    device.max_texture_dimension = 16384U;
    device.max_dispatch_groups[0] = 65535U;
    device.max_dispatch_groups[1] = 65535U;
    device.max_dispatch_groups[2] = 65535U;
    device.feature_bits = DAK_GPU_FEATURE_DEVICE_REMOVED_RECOVERY;
    device.capabilities_verified = true;
    return device;
}

static DakGpuBackendOps make_runtime_ops(void)
{
    DakGpuBackendOps ops;
    (void)memset(&ops, 0, sizeof(ops));
    ops.abi_version = DAK_GPU_ABI_VERSION;
    ops.struct_size = (uint32_t)sizeof(ops);
    ops.create_resource = mock_create;
    ops.destroy_resource = mock_destroy;
    ops.submit = mock_submit;
    ops.wait_fence = mock_wait;
    ops.recover = mock_legacy_recover;
    return ops;
}

static DakGpuFaultGuardOpsV1 make_guard_ops(void)
{
    DakGpuFaultGuardOpsV1 ops;
    (void)memset(&ops, 0, sizeof(ops));
    ops.abi_version = DAK_GPU_FAULT_GUARD_ABI_VERSION;
    ops.struct_size = (uint32_t)sizeof(ops);
    ops.quiesce = mock_quiesce;
    ops.reset_queue = mock_reset_queue;
    ops.rebuild_context = mock_rebuild_context;
    ops.reset_device = mock_reset_device;
    ops.resume = mock_resume;
    ops.resource_lost = mock_resource_lost;
    return ops;
}

static DakGpuFaultGuardPolicyV1 make_policy(bool allow_device_reset)
{
    DakGpuFaultGuardPolicyV1 policy;
    (void)memset(&policy, 0, sizeof(policy));
    policy.abi_version = DAK_GPU_FAULT_GUARD_ABI_VERSION;
    policy.struct_size = (uint32_t)sizeof(policy);
    policy.max_queue_reset_attempts = 2U;
    policy.allow_device_reset = allow_device_reset;
    return policy;
}

static DakGpuFaultEventV1 make_fault(DakGpuFaultReason reason)
{
    DakGpuFaultEventV1 fault;
    (void)memset(&fault, 0, sizeof(fault));
    fault.abi_version = DAK_GPU_FAULT_GUARD_ABI_VERSION;
    fault.struct_size = (uint32_t)sizeof(fault);
    fault.event_id = 42U;
    fault.timestamp_ns = 1000000U;
    fault.device_id = 0x5678U;
    fault.context_id = 7U;
    fault.queue_id = 1U;
    fault.reason = reason;
    fault.backend_status = DAK_GPU_DEVICE_LOST;
    return fault;
}

static bool make_runtime(DakGpuRuntime *runtime, MockBackend *backend)
{
    const DakGpuDeviceInfo device = make_device();
    const DakGpuBackendOps ops = make_runtime_ops();
    return dak_gpu_runtime_init(runtime, &device, &ops, backend) == DAK_GPU_OK;
}

static bool create_resource(DakGpuRuntime *runtime, DakGpuResource *resource)
{
    const DakGpuResourceDesc desc = {
        DAK_GPU_RESOURCE_BUFFER, 1U, 0U, 0U, 0U, 1U, 1U, 0U, 4096U
    };
    return dak_gpu_resource_create(runtime, &desc, resource) == DAK_GPU_OK;
}

static DakGpuFaultGuardResult run_to_terminal(DakGpuFaultGuard *guard)
{
    uint32_t step;
    for (step = 0U; step < 160U; ++step) {
        const DakGpuFaultGuardResult result = dak_gpu_fault_guard_step(guard);
        if (result != DAK_GPU_FAULT_GUARD_IN_PROGRESS) {
            return result;
        }
    }
    return DAK_GPU_FAULT_GUARD_INVALID_STATE;
}

static void test_queue_recovery_keeps_resources(void)
{
    MockBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuFaultGuard guard;
    DakGpuFaultGuardOpsV1 ops = make_guard_ops();
    DakGpuFaultGuardPolicyV1 policy = make_policy(false);
    DakGpuFaultEventV1 fault = make_fault(DAK_GPU_FAULT_QUEUE_TIMEOUT);
    DakGpuResource resource;

    assert(make_runtime(&runtime, &backend));
    assert(create_resource(&runtime, &resource));
    assert(dak_gpu_fault_guard_init(&guard, &runtime, &ops, &policy, &backend) ==
           DAK_GPU_FAULT_GUARD_OK);
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_IN_PROGRESS);
    assert(runtime.device_lost);
    assert(run_to_terminal(&guard) == DAK_GPU_FAULT_GUARD_OK);
    assert(!runtime.device_lost);
    assert(backend.queue_reset_calls == 1U);
    assert(backend.context_rebuild_calls == 1U);
    assert(backend.device_reset_calls == 0U);
    assert(dak_gpu_resource_find(&runtime, resource.resource_id) != NULL);
}

static void test_queue_retry_is_bounded_and_resets_device(void)
{
    MockBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuFaultGuard guard;
    DakGpuFaultGuardOpsV1 ops = make_guard_ops();
    DakGpuFaultGuardPolicyV1 policy = make_policy(true);
    DakGpuFaultEventV1 fault = make_fault(DAK_GPU_FAULT_QUEUE_TIMEOUT);
    DakGpuResource resource;

    backend.queue_reset_fails = true;
    assert(make_runtime(&runtime, &backend));
    assert(create_resource(&runtime, &resource));
    runtime.last_submitted_fence = 99U;
    assert(dak_gpu_fault_guard_init(&guard, &runtime, &ops, &policy, &backend) ==
           DAK_GPU_FAULT_GUARD_OK);
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_IN_PROGRESS);
    assert(run_to_terminal(&guard) == DAK_GPU_FAULT_GUARD_OK);
    assert(backend.queue_reset_calls == 2U);
    assert(backend.device_reset_calls == 1U);
    assert(backend.resource_lost_calls == 1U);
    assert(guard.invalidated_resource_count == 1U);
    assert(guard.device_reset_used);
    assert(runtime.last_submitted_fence == 0U);
    assert(dak_gpu_resource_find(&runtime, resource.resource_id) == NULL);
}

static void test_device_reset_is_opt_in_and_capability_gated(void)
{
    MockBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuFaultGuard guard;
    DakGpuFaultGuardOpsV1 ops = make_guard_ops();
    DakGpuFaultGuardPolicyV1 policy = make_policy(false);
    DakGpuFaultEventV1 fault = make_fault(DAK_GPU_FAULT_DEVICE_REMOVED);

    assert(make_runtime(&runtime, &backend));
    assert(dak_gpu_fault_guard_init(&guard, &runtime, &ops, &policy, &backend) ==
           DAK_GPU_FAULT_GUARD_OK);
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_IN_PROGRESS);
    assert(run_to_terminal(&guard) == DAK_GPU_FAULT_GUARD_CAPABILITY_DENIED);
    assert(runtime.device_lost && backend.device_reset_calls == 0U);

    policy.allow_device_reset = true;
    runtime.device.feature_bits = 0U;
    assert(dak_gpu_fault_guard_init(&guard, &runtime, &ops, &policy, &backend) ==
           DAK_GPU_FAULT_GUARD_OK);
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_IN_PROGRESS);
    assert(run_to_terminal(&guard) == DAK_GPU_FAULT_GUARD_CAPABILITY_DENIED);
    assert(runtime.device_lost && backend.device_reset_calls == 0U);

    runtime.device.feature_bits = DAK_GPU_FEATURE_DEVICE_REMOVED_RECOVERY;
    runtime.device.capabilities_verified = false;
    assert(dak_gpu_fault_guard_init(&guard, &runtime, &ops, &policy, &backend) ==
           DAK_GPU_FAULT_GUARD_OK);
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_IN_PROGRESS);
    assert(run_to_terminal(&guard) == DAK_GPU_FAULT_GUARD_CAPABILITY_DENIED);
    assert(runtime.device_lost && backend.device_reset_calls == 0U);
}

static void test_missing_context_rebuild_never_resumes_stale_context(void)
{
    MockBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuFaultGuard guard;
    DakGpuFaultGuardOpsV1 ops = make_guard_ops();
    DakGpuFaultGuardPolicyV1 policy = make_policy(false);
    DakGpuFaultEventV1 fault = make_fault(DAK_GPU_FAULT_QUEUE_TIMEOUT);

    ops.rebuild_context = NULL;
    assert(make_runtime(&runtime, &backend));
    assert(dak_gpu_fault_guard_init(&guard, &runtime, &ops, &policy, &backend) ==
           DAK_GPU_FAULT_GUARD_OK);
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_IN_PROGRESS);
    assert(run_to_terminal(&guard) == DAK_GPU_FAULT_GUARD_CAPABILITY_DENIED);
    assert(backend.queue_reset_calls == 1U);
    assert(backend.resume_calls == 0U);
    assert(runtime.device_lost);
}

static void test_context_rebuild_falls_back_to_device_reset(void)
{
    MockBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuFaultGuard guard;
    DakGpuFaultGuardOpsV1 ops = make_guard_ops();
    DakGpuFaultGuardPolicyV1 policy = make_policy(true);
    DakGpuFaultEventV1 fault = make_fault(DAK_GPU_FAULT_CONTEXT_LOST);

    backend.context_rebuild_fails = true;
    assert(make_runtime(&runtime, &backend));
    assert(dak_gpu_fault_guard_init(&guard, &runtime, &ops, &policy, &backend) ==
           DAK_GPU_FAULT_GUARD_OK);
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_IN_PROGRESS);
    assert(run_to_terminal(&guard) == DAK_GPU_FAULT_GUARD_OK);
    assert(backend.context_rebuild_calls == 1U);
    assert(backend.device_reset_calls == 1U);
}

static void test_legacy_recovery_callback_and_failed_resume(void)
{
    MockBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuFaultGuard guard;
    DakGpuFaultGuardOpsV1 ops = make_guard_ops();
    DakGpuFaultGuardPolicyV1 policy = make_policy(true);
    DakGpuFaultEventV1 fault = make_fault(DAK_GPU_FAULT_DRIVER_FAILURE);

    ops.reset_device = NULL;
    assert(make_runtime(&runtime, &backend));
    assert(dak_gpu_fault_guard_init(&guard, &runtime, &ops, &policy, &backend) ==
           DAK_GPU_FAULT_GUARD_OK);
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_IN_PROGRESS);
    assert(run_to_terminal(&guard) == DAK_GPU_FAULT_GUARD_OK);
    assert(backend.device_reset_calls == 1U && guard.device_reset_used);

    fault.event_id++;
    fault.reason = DAK_GPU_FAULT_QUEUE_TIMEOUT;
    backend.resume_fails = true;
    policy.allow_device_reset = false;
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_IN_PROGRESS);
    assert(run_to_terminal(&guard) == DAK_GPU_FAULT_GUARD_BACKEND_ERROR);
    assert(runtime.device_lost && guard.stage == DAK_GPU_FAULT_GUARD_FAILED);
}

static void test_invalid_event_and_policy_are_rejected(void)
{
    MockBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuFaultGuard guard;
    DakGpuFaultGuardOpsV1 ops = make_guard_ops();
    DakGpuFaultGuardPolicyV1 policy = make_policy(true);
    DakGpuFaultEventV1 fault = make_fault(DAK_GPU_FAULT_QUEUE_TIMEOUT);

    assert(make_runtime(&runtime, &backend));
    assert(dak_gpu_fault_guard_init(&guard, &runtime, &ops, &policy, &backend) ==
           DAK_GPU_FAULT_GUARD_OK);
    fault.queue_id = runtime.device.queue_count;
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_INVALID_ARGUMENT);
    fault = make_fault(DAK_GPU_FAULT_QUEUE_TIMEOUT);
    fault.device_id++;
    assert(dak_gpu_fault_guard_begin(&guard, &fault) == DAK_GPU_FAULT_GUARD_INVALID_ARGUMENT);
    policy.max_queue_reset_attempts = DAK_GPU_FAULT_GUARD_MAX_QUEUE_RESET_ATTEMPTS + 1U;
    assert(dak_gpu_fault_guard_init(&guard, &runtime, &ops, &policy, &backend) ==
           DAK_GPU_FAULT_GUARD_INVALID_ARGUMENT);
}

int main(void)
{
    test_queue_recovery_keeps_resources();
    test_queue_retry_is_bounded_and_resets_device();
    test_device_reset_is_opt_in_and_capability_gated();
    test_missing_context_rebuild_never_resumes_stale_context();
    test_context_rebuild_falls_back_to_device_reset();
    test_legacy_recovery_callback_and_failed_resume();
    test_invalid_event_and_policy_are_rejected();
    puts("DAK GPU fault guard recovery contracts passed.");
    return 0;
}
