#include "dak/graphics/double_hyper.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct MockBackend {
    uint64_t next_handle;
    uint64_t next_fence;
} MockBackend;

typedef struct SubmitState {
    uint32_t calls;
    uint64_t total_work;
    bool fail_on_second;
} SubmitState;

static DakGpuStatus mock_create(
    void *user_data, const DakGpuResourceDesc *description, uint64_t *handle
)
{
    MockBackend *backend = (MockBackend *)user_data;
    assert(description != NULL && handle != NULL);
    *handle = ++backend->next_handle;
    return DAK_GPU_OK;
}

static DakGpuStatus mock_destroy(void *user_data, uint64_t handle)
{
    (void)user_data;
    return handle != 0U ? DAK_GPU_OK : DAK_GPU_INVALID_ARGUMENT;
}

static DakGpuStatus mock_submit(
    void *user_data, const DakGpuCommandList *commands, uint64_t *fence
)
{
    MockBackend *backend = (MockBackend *)user_data;
    assert(commands != NULL && fence != NULL);
    *fence = ++backend->next_fence;
    return DAK_GPU_OK;
}

static DakGpuStatus mock_wait(void *user_data, uint64_t fence)
{
    (void)user_data;
    return fence != 0U ? DAK_GPU_OK : DAK_GPU_INVALID_ARGUMENT;
}

static DakGpuDeviceInfo make_device(uint64_t features)
{
    DakGpuDeviceInfo device;
    (void)memset(&device, 0, sizeof(device));
    device.abi_version = DAK_GPU_ABI_VERSION;
    device.struct_size = (uint32_t)sizeof(device);
    device.backend = DAK_GPU_BACKEND_VULKAN;
    device.vendor_id = 0x1234U;
    device.device_id = 0x5678U;
    device.queue_count = 3U;
    device.max_texture_dimension = 16384U;
    device.max_dispatch_groups[0] = 65535U;
    device.max_dispatch_groups[1] = 65535U;
    device.max_dispatch_groups[2] = 65535U;
    device.dedicated_vram_bytes = UINT64_C(8) * 1024U * 1024U;
    device.feature_bits = features;
    device.capabilities_verified = true;
    (void)snprintf(device.driver_version, sizeof(device.driver_version), "mock-1.0");
    return device;
}

static DakGpuBackendOps make_operations(void)
{
    DakGpuBackendOps operations;
    (void)memset(&operations, 0, sizeof(operations));
    operations.abi_version = DAK_GPU_ABI_VERSION;
    operations.struct_size = (uint32_t)sizeof(operations);
    operations.create_resource = mock_create;
    operations.destroy_resource = mock_destroy;
    operations.submit = mock_submit;
    operations.wait_fence = mock_wait;
    return operations;
}

static void init_endpoint(
    DakGpuRuntime *runtime,
    MockBackend *backend,
    DakDhDeviceEndpoint *endpoint,
    uint32_t device_id,
    uint32_t interop_group,
    uint64_t throughput
)
{
    const uint64_t features = DAK_GPU_FEATURE_COMPUTE |
        DAK_GPU_FEATURE_GRAPHICS | DAK_GPU_FEATURE_COMMAND_QUEUES |
        DAK_GPU_FEATURE_FENCES | DAK_GPU_FEATURE_MULTI_GPU;
    const DakGpuDeviceInfo device = make_device(features);
    const DakGpuBackendOps operations = make_operations();
    assert(dak_gpu_runtime_init(runtime, &device, &operations, backend) == DAK_GPU_OK);
    (void)memset(endpoint, 0, sizeof(*endpoint));
    endpoint->abi_version = DAK_DH_ABI_VERSION;
    endpoint->struct_size = (uint32_t)sizeof(*endpoint);
    endpoint->device_id = device_id;
    endpoint->interop_group = interop_group;
    endpoint->runtime = runtime;
    endpoint->measured_throughput_units = throughput;
    endpoint->usable_memory_bytes = UINT64_C(8) * 1024U * 1024U;
    endpoint->provider_interop_verified = true;
    endpoint->peer_memory_verified = true;
}

static DakDhWorkload make_workload(void)
{
    DakDhWorkload workload;
    (void)memset(&workload, 0, sizeof(workload));
    workload.abi_version = DAK_DH_ABI_VERSION;
    workload.struct_size = (uint32_t)sizeof(workload);
    workload.total_work_units = 1000U;
    workload.scratch_bytes_per_unit = 1024U;
    workload.queue = DAK_GPU_QUEUE_COMPUTE;
    workload.independent_chunks = true;
    workload.allow_multi_gpu = true;
    workload.allow_cpu_fallback = true;
    return workload;
}

static int mock_submit_slice(
    void *user_data,
    const DakDhDeviceEndpoint *device,
    const DakDhSlice *slice
)
{
    SubmitState *state = (SubmitState *)user_data;
    assert(device != NULL && slice != NULL);
    assert(device->device_id == slice->device_id);
    ++state->calls;
    if (state->fail_on_second && state->calls == 2U) return -1;
    state->total_work += slice->work_units;
    return 0;
}

static void test_double_hyper_partitions_work_exactly(void)
{
    DakGpuRuntime runtime_a;
    DakGpuRuntime runtime_b;
    MockBackend backend_a = { 0U, 0U };
    MockBackend backend_b = { 0U, 0U };
    DakDhDeviceEndpoint endpoint_a;
    DakDhDeviceEndpoint endpoint_b;
    DakDhOrchestrator orchestrator;
    DakDhWorkload workload = make_workload();
    DakDhPlan plan;
    DakDhDispatchReport report;
    SubmitState submitted = { 0U, 0U, false };

    init_endpoint(&runtime_a, &backend_a, &endpoint_a, 1U, 7U, 100U);
    init_endpoint(&runtime_b, &backend_b, &endpoint_b, 2U, 7U, 300U);
    assert(dak_dh_init(&orchestrator) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint_a) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint_b) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint_b) == DAK_DH_DUPLICATE_DEVICE);

    assert(dak_dh_plan_workload(&orchestrator, &workload, &plan) == DAK_DH_OK);
    assert(plan.mode == DAK_DH_MODE_DOUBLE_HYPER);
    assert(plan.slice_count == 2U && plan.device_count == 2U);
    assert(plan.slices[0].work_units + plan.slices[1].work_units == 1000U);
    assert(plan.slices[0].work_offset == 0U);
    assert(plan.slices[1].work_offset == plan.slices[0].work_units);
    assert(plan.slices[0].device_id == 2U);
    assert(plan.slices[1].device_id == 1U);

    assert(dak_dh_submit_plan(&orchestrator, &plan, mock_submit_slice,
                              &submitted, &report) == DAK_DH_OK);
    assert(report.submitted_slices == 2U);
    assert(submitted.calls == 2U && submitted.total_work == 1000U);
}

static void test_non_independent_workload_uses_one_adapter(void)
{
    DakGpuRuntime runtime_a;
    DakGpuRuntime runtime_b;
    MockBackend backend_a = { 0U, 0U };
    MockBackend backend_b = { 0U, 0U };
    DakDhDeviceEndpoint endpoint_a;
    DakDhDeviceEndpoint endpoint_b;
    DakDhOrchestrator orchestrator;
    DakDhWorkload workload = make_workload();
    DakDhPlan plan;

    init_endpoint(&runtime_a, &backend_a, &endpoint_a, 1U, 4U, 200U);
    init_endpoint(&runtime_b, &backend_b, &endpoint_b, 2U, 4U, 300U);
    assert(dak_dh_init(&orchestrator) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint_a) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint_b) == DAK_DH_OK);

    workload.independent_chunks = false;
    assert(dak_dh_plan_workload(&orchestrator, &workload, &plan) == DAK_DH_OK);
    assert(plan.mode == DAK_DH_MODE_SINGLE_GPU);
    assert(plan.slice_count == 1U && plan.slices[0].device_id == 2U);
}

static void test_peer_memory_requires_verified_provider_path(void)
{
    DakGpuRuntime runtime_a;
    DakGpuRuntime runtime_b;
    MockBackend backend_a = { 0U, 0U };
    MockBackend backend_b = { 0U, 0U };
    DakDhDeviceEndpoint endpoint_a;
    DakDhDeviceEndpoint endpoint_b;
    DakDhOrchestrator orchestrator;
    DakDhWorkload workload = make_workload();
    DakDhPlan plan;

    init_endpoint(&runtime_a, &backend_a, &endpoint_a, 1U, 4U, 200U);
    init_endpoint(&runtime_b, &backend_b, &endpoint_b, 2U, 4U, 300U);
    endpoint_b.peer_memory_verified = false;
    assert(dak_dh_init(&orchestrator) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint_a) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint_b) == DAK_DH_OK);

    workload.requires_peer_memory = true;
    assert(dak_dh_plan_workload(&orchestrator, &workload, &plan) == DAK_DH_OK);
    assert(plan.mode == DAK_DH_MODE_SINGLE_GPU);
    assert(plan.slice_count == 1U);
}

static void test_unverified_capabilities_fail_closed_to_cpu(void)
{
    DakGpuRuntime runtime;
    MockBackend backend = { 0U, 0U };
    DakGpuDeviceInfo device = make_device(DAK_GPU_FEATURE_COMPUTE |
        DAK_GPU_FEATURE_COMMAND_QUEUES);
    DakGpuBackendOps operations = make_operations();
    DakDhDeviceEndpoint endpoint;
    DakDhOrchestrator orchestrator;
    DakDhWorkload workload = make_workload();
    DakDhPlan plan;
    DakDhDispatchReport report;

    device.capabilities_verified = false;
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    (void)memset(&endpoint, 0, sizeof(endpoint));
    endpoint.abi_version = DAK_DH_ABI_VERSION;
    endpoint.struct_size = (uint32_t)sizeof(endpoint);
    endpoint.device_id = 4U;
    endpoint.runtime = &runtime;
    endpoint.measured_throughput_units = 100U;
    endpoint.usable_memory_bytes = 1024U;
    assert(dak_dh_init(&orchestrator) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint) == DAK_DH_CAPABILITY_DENIED);
    assert(dak_dh_plan_workload(&orchestrator, &workload, &plan) == DAK_DH_OK);
    assert(plan.mode == DAK_DH_MODE_CPU_FALLBACK);
    assert(plan.cpu_fallback_required);
    assert(dak_dh_submit_plan(&orchestrator, &plan, mock_submit_slice,
                              NULL, &report) == DAK_DH_CPU_FALLBACK_REQUIRED);
}

static void test_memory_budget_rejects_oversized_partition(void)
{
    DakGpuRuntime runtime;
    MockBackend backend = { 0U, 0U };
    DakDhDeviceEndpoint endpoint;
    DakDhOrchestrator orchestrator;
    DakDhWorkload workload = make_workload();
    DakDhPlan plan;

    init_endpoint(&runtime, &backend, &endpoint, 1U, 0U, 100U);
    endpoint.usable_memory_bytes = 128U;
    assert(dak_dh_init(&orchestrator) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint) == DAK_DH_OK);
    assert(dak_dh_plan_workload(&orchestrator, &workload, &plan) == DAK_DH_OK);
    assert(plan.mode == DAK_DH_MODE_CPU_FALLBACK);
}

static void test_provider_failure_is_not_replayed(void)
{
    DakGpuRuntime runtime_a;
    DakGpuRuntime runtime_b;
    MockBackend backend_a = { 0U, 0U };
    MockBackend backend_b = { 0U, 0U };
    DakDhDeviceEndpoint endpoint_a;
    DakDhDeviceEndpoint endpoint_b;
    DakDhOrchestrator orchestrator;
    DakDhWorkload workload = make_workload();
    DakDhPlan plan;
    DakDhDispatchReport report;
    SubmitState submitted = { 0U, 0U, true };

    init_endpoint(&runtime_a, &backend_a, &endpoint_a, 1U, 7U, 100U);
    init_endpoint(&runtime_b, &backend_b, &endpoint_b, 2U, 7U, 300U);
    assert(dak_dh_init(&orchestrator) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint_a) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint_b) == DAK_DH_OK);
    assert(dak_dh_plan_workload(&orchestrator, &workload, &plan) == DAK_DH_OK);

    assert(dak_dh_submit_plan(&orchestrator, &plan, mock_submit_slice,
                              &submitted, &report) == DAK_DH_CALLBACK_FAILED);
    assert(report.submitted_slices == 1U);
    assert(report.failed_slice_index == 1U);
    assert(submitted.calls == 2U);
}

static void test_generation_minus_two_profile_masks_features(void)
{
    const uint64_t features = DAK_GPU_FEATURE_COMPUTE |
        DAK_GPU_FEATURE_GRAPHICS | DAK_GPU_FEATURE_MULTI_GPU |
        DAK_GPU_FEATURE_HARDWARE_RAY_TRACING | DAK_GPU_FEATURE_FP16;
    const DakGpuDeviceInfo device = make_device(features);
    DakDhCompatProfile profile;
    const uint64_t ceiling = DAK_GPU_FEATURE_COMPUTE |
        DAK_GPU_FEATURE_GRAPHICS | DAK_GPU_FEATURE_FP16;

    assert(dak_dh_make_compat_profile(
        &device, 3U, 8U, 6U, ceiling, UINT64_C(4) * 1024U * 1024U,
        8192U, &profile) == DAK_DH_OK);
    assert(profile.profile_only && !profile.allocates_memory);
    assert(profile.target_generation_rank + 2U == profile.current_generation_rank);
    assert(profile.feature_bits == ceiling);
    assert((profile.feature_bits & DAK_GPU_FEATURE_MULTI_GPU) == 0U);
    assert(profile.max_texture_dimension == 8192U);
    assert(profile.memory_limit_bytes == UINT64_C(4) * 1024U * 1024U);

    assert(dak_dh_make_compat_profile(
        &device, 3U, 8U, 5U, ceiling, 1024U, 8192U, &profile) ==
        DAK_DH_INVALID_ARGUMENT);
}

static void test_unregister_and_invalid_workload(void)
{
    DakGpuRuntime runtime;
    MockBackend backend = { 0U, 0U };
    DakDhDeviceEndpoint endpoint;
    DakDhOrchestrator orchestrator;
    DakDhWorkload workload = make_workload();
    DakDhPlan plan;

    init_endpoint(&runtime, &backend, &endpoint, 5U, 0U, 100U);
    assert(dak_dh_init(&orchestrator) == DAK_DH_OK);
    assert(dak_dh_register_device(&orchestrator, &endpoint) == DAK_DH_OK);
    assert(dak_dh_unregister_device(&orchestrator, 5U) == DAK_DH_OK);
    assert(dak_dh_unregister_device(&orchestrator, 5U) == DAK_DH_NOT_FOUND);
    workload.total_work_units = DAK_DH_MAX_WORK_UNITS + 1U;
    assert(dak_dh_plan_workload(&orchestrator, &workload, &plan) ==
           DAK_DH_INVALID_ARGUMENT);
}

int main(void)
{
    test_double_hyper_partitions_work_exactly();
    test_non_independent_workload_uses_one_adapter();
    test_peer_memory_requires_verified_provider_path();
    test_unverified_capabilities_fail_closed_to_cpu();
    test_memory_budget_rejects_oversized_partition();
    test_provider_failure_is_not_replayed();
    test_generation_minus_two_profile_masks_features();
    test_unregister_and_invalid_workload();
    (void)puts("Double-Hyper v1: PASS");
    return 0;
}
