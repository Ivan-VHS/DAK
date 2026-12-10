#include "dak/graphics/gpu_runtime.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct MockGpuBackend {
    uint64_t next_handle;
    uint64_t next_fence;
    uint32_t create_calls;
    uint32_t submit_calls;
    uint32_t wait_calls;
    uint32_t present_calls;
    uint32_t compile_calls;
    uint32_t ray_pipeline_calls;
    bool fail_recovery;
    bool lose_on_submit;
} MockGpuBackend;

static DakGpuStatus mock_create_resource(void *user_data, const DakGpuResourceDesc *description, uint64_t *handle)
{
    MockGpuBackend *backend = (MockGpuBackend *)user_data;
    assert(description != NULL && handle != NULL);
    ++backend->create_calls;
    *handle = ++backend->next_handle;
    return DAK_GPU_OK;
}
static DakGpuStatus mock_destroy_resource(void *user_data, uint64_t handle)
{
    (void)user_data;
    return handle != 0U ? DAK_GPU_OK : DAK_GPU_INVALID_ARGUMENT;
}
static DakGpuStatus mock_submit(void *user_data, const DakGpuCommandList *commands, uint64_t *fence)
{
    MockGpuBackend *backend = (MockGpuBackend *)user_data;
    assert(commands != NULL && commands->command_count > 0U);
    ++backend->submit_calls;
    if (backend->lose_on_submit) return DAK_GPU_DEVICE_LOST;
    *fence = ++backend->next_fence;
    return DAK_GPU_OK;
}
static DakGpuStatus mock_wait_fence(void *user_data, uint64_t fence)
{
    MockGpuBackend *backend = (MockGpuBackend *)user_data;
    assert(fence > 0U);
    ++backend->wait_calls;
    return DAK_GPU_OK;
}
static DakGpuStatus mock_compile_shader(void *user_data, const DakGpuShaderRequest *request, DakGpuShaderBinary *binary)
{
    MockGpuBackend *backend = (MockGpuBackend *)user_data;
    static const uint8_t output[] = { 0x03U, 0x02U, 0x23U, 0x07U };
    ++backend->compile_calls;
    assert(request->source_bytes > 0U);
    if (binary->capacity < sizeof(output)) return DAK_GPU_CAPACITY;
    (void)memcpy(binary->bytes, output, sizeof(output));
    binary->byte_count = sizeof(output);
    binary->reflection_hash = 0x11223344U;
    return DAK_GPU_OK;
}
static DakGpuStatus mock_create_ray_pipeline(void *user_data, const DakGpuRayPipelineDesc *description, uint64_t *handle)
{
    MockGpuBackend *backend = (MockGpuBackend *)user_data;
    assert(description->sbt_record_count > 0U);
    ++backend->ray_pipeline_calls;
    *handle = 900U;
    return DAK_GPU_OK;
}
static DakGpuStatus mock_present(void *user_data, uint32_t sync_interval, bool allow_tearing)
{
    MockGpuBackend *backend = (MockGpuBackend *)user_data;
    (void)sync_interval; (void)allow_tearing;
    ++backend->present_calls;
    return DAK_GPU_OK;
}
static DakGpuStatus mock_recover(void *user_data)
{
    MockGpuBackend *backend = (MockGpuBackend *)user_data;
    return backend->fail_recovery ? DAK_GPU_BACKEND_ERROR : DAK_GPU_OK;
}

static DakGpuDeviceInfo make_device(uint64_t features)
{
    DakGpuDeviceInfo device;
    (void)memset(&device, 0, sizeof(device));
    device.abi_version = DAK_GPU_ABI_VERSION;
    device.struct_size = (uint32_t)sizeof(device);
    device.backend = DAK_GPU_BACKEND_REFERENCE;
    device.vendor_id = 0x1234U; device.device_id = 0x5678U;
    device.queue_count = 3U; device.max_texture_dimension = 16384U;
    device.max_dispatch_groups[0] = 65535U;
    device.max_dispatch_groups[1] = 65535U;
    device.max_dispatch_groups[2] = 65535U;
    device.dedicated_vram_bytes = UINT64_C(1073741824);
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
    operations.create_resource = mock_create_resource;
    operations.destroy_resource = mock_destroy_resource;
    operations.submit = mock_submit;
    operations.wait_fence = mock_wait_fence;
    operations.compile_shader = mock_compile_shader;
    operations.create_ray_pipeline = mock_create_ray_pipeline;
    operations.present = mock_present;
    operations.recover = mock_recover;
    return operations;
}

static void test_runtime_and_resource_lifecycle(void)
{
    MockGpuBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(DAK_GPU_FEATURE_COMMAND_QUEUES |
        DAK_GPU_FEATURE_FENCES | DAK_GPU_FEATURE_COMMITTED_RESOURCES);
    DakGpuBackendOps operations = make_operations();
    DakGpuResourceDesc description = { DAK_GPU_RESOURCE_BUFFER, 1U, 0U, 0U, 0U, 1U, 1U, 0U, 4096U };
    DakGpuResource resource;
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    assert(dak_gpu_device_supports(&runtime, DAK_GPU_FEATURE_FENCES));
    assert(!dak_gpu_device_supports(&runtime, DAK_GPU_FEATURE_HARDWARE_RAY_TRACING));
    assert(dak_gpu_resource_create(&runtime, &description, &resource) == DAK_GPU_OK);
    assert(resource.alive && resource.backend_handle != 0U);
    assert(dak_gpu_resource_find(&runtime, resource.resource_id) != NULL);
    assert(backend.create_calls == 1U);
    assert(dak_gpu_resource_destroy(&runtime, resource.resource_id) == DAK_GPU_OK);
    assert(dak_gpu_resource_find(&runtime, resource.resource_id) == NULL);
    assert(dak_gpu_resource_destroy(&runtime, resource.resource_id) == DAK_GPU_NOT_FOUND);
}

static void test_command_states_and_fences(void)
{
    MockGpuBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(DAK_GPU_FEATURE_COMMAND_QUEUES |
        DAK_GPU_FEATURE_FENCES | DAK_GPU_FEATURE_COMPUTE);
    DakGpuBackendOps operations = make_operations();
    DakGpuResourceDesc description = { DAK_GPU_RESOURCE_BUFFER, 1U, 0U, 0U, 0U, 1U, 1U, 0U, 1024U };
    DakGpuResource resource;
    DakGpuCommandList list;
    uint64_t fence = 0U;
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    assert(dak_gpu_resource_create(&runtime, &description, &resource) == DAK_GPU_OK);
    dak_gpu_command_list_init(&list, DAK_GPU_QUEUE_COMPUTE);
    assert(dak_gpu_command_dispatch(&runtime, &list, resource.resource_id, 1U, 1U, 1U) == DAK_GPU_INVALID_STATE);
    assert(dak_gpu_command_barrier(&runtime, &list, resource.resource_id,
        DAK_GPU_STATE_COMMON, DAK_GPU_STATE_UNORDERED_ACCESS) == DAK_GPU_OK);
    assert(dak_gpu_command_dispatch(&runtime, &list, resource.resource_id, 8U, 4U, 1U) == DAK_GPU_OK);
    assert(dak_gpu_submit(&runtime, &list, &fence) == DAK_GPU_OK);
    assert(fence == 1U && backend.submit_calls == 1U);
    assert(dak_gpu_resource_find(&runtime, resource.resource_id)->state == DAK_GPU_STATE_UNORDERED_ACCESS);
    assert(dak_gpu_wait_fence(&runtime, fence) == DAK_GPU_OK);
    assert(dak_gpu_wait_fence(&runtime, fence + 1U) == DAK_GPU_INVALID_STATE);
    assert(backend.wait_calls == 1U);
}

static void test_descriptor_heap_is_bounded(void)
{
    MockGpuBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(DAK_GPU_FEATURE_DESCRIPTOR_HEAPS);
    DakGpuBackendOps operations = make_operations();
    DakGpuDescriptorHeap heap;
    uint32_t first = UINT32_MAX;
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    assert(dak_gpu_descriptor_heap_init(&runtime, &heap, 1U, 16U) == DAK_GPU_OK);
    assert(dak_gpu_descriptor_heap_allocate(&heap, 4U, &first) == DAK_GPU_OK);
    assert(first == 0U && heap.allocated == 4U);
    assert(dak_gpu_descriptor_heap_allocate(&heap, 13U, &first) == DAK_GPU_CAPACITY);
}

static void test_shader_compilation_requires_capability(void)
{
    MockGpuBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(DAK_GPU_FEATURE_SPIRV);
    DakGpuBackendOps operations = make_operations();
    const char source[] = "void main() {}";
    uint8_t bytes[32] = { 0U };
    DakGpuShaderRequest request = { DAK_GPU_SHADER_SPIRV, source, sizeof(source) - 1U, "main", "compute" };
    DakGpuShaderBinary binary = { DAK_GPU_SHADER_SPIRV, 0U, bytes, sizeof(bytes), 0U };
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    assert(dak_gpu_compile_shader(&runtime, &request, &binary) == DAK_GPU_OK);
    assert(binary.byte_count == 4U && backend.compile_calls == 1U);
    request.format = DAK_GPU_SHADER_DXIL;
    assert(dak_gpu_compile_shader(&runtime, &request, &binary) == DAK_GPU_CAPABILITY_DENIED);
}

static void test_ray_pipeline_and_dispatch_are_capability_gated(void)
{
    const uint64_t ray_features = DAK_GPU_FEATURE_HARDWARE_RAY_TRACING |
        DAK_GPU_FEATURE_BVH_TLAS | DAK_GPU_FEATURE_BVH_BLAS |
        DAK_GPU_FEATURE_INTERSECTION_SHADER | DAK_GPU_FEATURE_CLOSEST_HIT_SHADER |
        DAK_GPU_FEATURE_MISS_SHADER | DAK_GPU_FEATURE_SHADER_BINDING_TABLE |
        DAK_GPU_FEATURE_ROOT_SIGNATURES;
    MockGpuBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(ray_features);
    DakGpuBackendOps operations = make_operations();
    DakGpuRayPipelineDesc description = { 1U, 1U, 1U, 1U, 1U, 3U };
    uint64_t pipeline_handle = 0U, fence = 0U;
    DakGpuResourceDesc as_desc = { DAK_GPU_RESOURCE_ACCELERATION_STRUCTURE, 1U, 0U, 0U, 0U, 1U, 1U, 0U, 4096U };
    DakGpuResource acceleration_structure;
    DakGpuCommandList list;
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    assert(dak_gpu_ray_pipeline_create(&runtime, &description, &pipeline_handle) == DAK_GPU_OK);
    assert(pipeline_handle == 900U && backend.ray_pipeline_calls == 1U);
    assert(dak_gpu_resource_create(&runtime, &as_desc, &acceleration_structure) == DAK_GPU_OK);
    dak_gpu_command_list_init(&list, DAK_GPU_QUEUE_GRAPHICS);
    assert(dak_gpu_command_barrier(&runtime, &list, acceleration_structure.resource_id,
        DAK_GPU_STATE_COMMON, DAK_GPU_STATE_ACCELERATION_STRUCTURE) == DAK_GPU_OK);
    assert(dak_gpu_command_trace_rays(&runtime, &list, acceleration_structure.resource_id,
        1920U, 1080U, 1U) == DAK_GPU_OK);
    assert(dak_gpu_submit(&runtime, &list, &fence) == DAK_GPU_OK);
}

static void test_swap_chain_and_present(void)
{
    MockGpuBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(DAK_GPU_FEATURE_SWAP_CHAIN |
        DAK_GPU_FEATURE_VSYNC | DAK_GPU_FEATURE_HDR | DAK_GPU_FEATURE_REC2020_PQ);
    DakGpuBackendOps operations = make_operations();
    DakGpuSwapChainDesc description = {
        1920U, 1080U, 3U, DAK_GPU_PRESENT_FIFO,
        DAK_GPU_COLORSPACE_REC2020_PQ, true, false
    };
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    assert(dak_gpu_swap_chain_validate(&runtime, &description) == DAK_GPU_OK);
    assert(dak_gpu_present(&runtime, &description) == DAK_GPU_OK);
    description.request_vrr = true;
    assert(dak_gpu_present(&runtime, &description) == DAK_GPU_CAPABILITY_DENIED);
    assert(backend.present_calls == 1U);
}

static void test_device_loss_invalidates_resources_until_recovery(void)
{
    MockGpuBackend backend = { 0 };
    const uint64_t features = DAK_GPU_FEATURE_DEVICE_REMOVED_RECOVERY;
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(features);
    DakGpuBackendOps operations = make_operations();
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    assert(dak_gpu_mark_device_removed(&runtime) == DAK_GPU_OK);
    assert(dak_gpu_wait_fence(&runtime, 1U) == DAK_GPU_DEVICE_LOST);
    assert(dak_gpu_recover_device(&runtime) == DAK_GPU_OK);
    assert(!runtime.device_lost && runtime.last_submitted_fence == 0U);
}

static void test_copy_commands_validate_both_resources(void)
{
    MockGpuBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(DAK_GPU_FEATURE_COMMAND_QUEUES | DAK_GPU_FEATURE_FENCES);
    DakGpuBackendOps operations = make_operations();
    DakGpuResourceDesc description = { DAK_GPU_RESOURCE_BUFFER, 1U, 0U, 0U, 0U, 1U, 1U, 0U, 4096U };
    DakGpuResource source;
    DakGpuResource destination;
    DakGpuCommandList list;
    uint64_t fence = 0U;
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    assert(dak_gpu_resource_create(&runtime, &description, &source) == DAK_GPU_OK);
    assert(dak_gpu_resource_create(&runtime, &description, &destination) == DAK_GPU_OK);
    dak_gpu_command_list_init(&list, DAK_GPU_QUEUE_COPY);
    assert(dak_gpu_command_barrier(&runtime, &list, source.resource_id,
        DAK_GPU_STATE_COMMON, DAK_GPU_STATE_COPY_SOURCE) == DAK_GPU_OK);
    assert(dak_gpu_command_barrier(&runtime, &list, destination.resource_id,
        DAK_GPU_STATE_COMMON, DAK_GPU_STATE_COPY_DESTINATION) == DAK_GPU_OK);
    assert(dak_gpu_command_copy(&runtime, &list, source.resource_id,
        destination.resource_id, 2048U) == DAK_GPU_OK);
    assert(dak_gpu_submit(&runtime, &list, &fence) == DAK_GPU_OK);
    assert(fence == 1U);
}

static void test_submit_rejects_corrupted_command_lists(void)
{
    MockGpuBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(DAK_GPU_FEATURE_COMMAND_QUEUES |
        DAK_GPU_FEATURE_FENCES | DAK_GPU_FEATURE_COMPUTE);
    DakGpuBackendOps operations = make_operations();
    DakGpuCommandList list;
    uint64_t fence = 0U;
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    dak_gpu_command_list_init(&list, DAK_GPU_QUEUE_COMPUTE);
    list.command_count = 1U;
    list.commands[0].kind = DAK_GPU_COMMAND_DISPATCH;
    list.commands[0].x = 0U;
    list.commands[0].y = 1U;
    list.commands[0].z = 1U;
    assert(dak_gpu_submit(&runtime, &list, &fence) == DAK_GPU_INVALID_STATE);
    assert(backend.submit_calls == 0U);
}

static void test_unverified_device_features_fail_closed(void)
{
    MockGpuBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(DAK_GPU_FEATURE_COMPUTE);
    DakGpuBackendOps operations = make_operations();
    DakGpuCommandList list;
    device.capabilities_verified = false;
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    assert(!dak_gpu_device_supports(&runtime, DAK_GPU_FEATURE_COMPUTE));
    dak_gpu_command_list_init(&list, DAK_GPU_QUEUE_COMPUTE);
    assert(dak_gpu_command_dispatch(&runtime, &list, 0U, 1U, 1U, 1U) ==
           DAK_GPU_CAPABILITY_DENIED);
}

static void test_backend_device_loss_is_observed(void)
{
    MockGpuBackend backend = { 0 };
    DakGpuRuntime runtime;
    DakGpuDeviceInfo device = make_device(DAK_GPU_FEATURE_COMMAND_QUEUES | DAK_GPU_FEATURE_FENCES);
    DakGpuBackendOps operations = make_operations();
    DakGpuResourceDesc description = { DAK_GPU_RESOURCE_BUFFER, 1U, 0U, 0U, 0U, 1U, 1U, 0U, 1024U };
    DakGpuResource resource;
    DakGpuCommandList list;
    uint64_t fence = 0U;
    backend.lose_on_submit = true;
    assert(dak_gpu_runtime_init(&runtime, &device, &operations, &backend) == DAK_GPU_OK);
    assert(dak_gpu_resource_create(&runtime, &description, &resource) == DAK_GPU_OK);
    dak_gpu_command_list_init(&list, DAK_GPU_QUEUE_COPY);
    assert(dak_gpu_command_barrier(&runtime, &list, resource.resource_id,
        DAK_GPU_STATE_COMMON, DAK_GPU_STATE_COPY_SOURCE) == DAK_GPU_OK);
    assert(dak_gpu_submit(&runtime, &list, &fence) == DAK_GPU_DEVICE_LOST);
    assert(runtime.device_lost);
    assert(dak_gpu_resource_create(&runtime, &description, &resource) == DAK_GPU_DEVICE_LOST);
}

int main(void)
{
    test_runtime_and_resource_lifecycle();
    test_unverified_device_features_fail_closed();
    test_command_states_and_fences();
    test_backend_device_loss_is_observed();
    test_copy_commands_validate_both_resources();
    test_submit_rejects_corrupted_command_lists();
    test_descriptor_heap_is_bounded();
    test_shader_compilation_requires_capability();
    test_ray_pipeline_and_dispatch_are_capability_gated();
    test_swap_chain_and_present();
    test_device_loss_invalidates_resources_until_recovery();
    puts("DAK GPU runtime contracts passed.");
    return 0;
}
