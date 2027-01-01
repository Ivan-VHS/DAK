#include "dak_compute_fabric.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    (void)fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); return 1; \
} } while (0)

static DakCfStatus test_submit(void *context, const DakCfJob *job, DakCfResult *result)
{
    uint64_t *sequence = (uint64_t *)context;
    if (job->operation != DAK_CF_JOB_COPY || job->input_bytes > job->output_capacity)
        return DAK_CF_UNSUPPORTED;
    memcpy(job->output, job->input, job->input_bytes);
    result->output_bytes = job->input_bytes;
    result->provider_sequence = ++(*sequence);
    return DAK_CF_OK;
}

static DakCfStatus test_dma_map(void *context, void *address, size_t length, uint64_t *handle)
{
    (void)context;
    if (address == NULL || length == 0u || handle == NULL) return DAK_CF_INVALID_ARGUMENT;
    *handle = UINT64_C(0x1234);
    return DAK_CF_OK;
}

static DakCfStatus test_dma_unmap(void *context, uint64_t handle)
{
    (void)context;
    return handle == UINT64_C(0x1234) ? DAK_CF_OK : DAK_CF_NOT_FOUND;
}

static int test_registry_and_dispatch(void)
{
    DakCfRegistry registry;
    DakCfDeviceDescriptor descriptor, descriptor2;
    const DakCfDeviceDescriptor *selected = NULL;
    uint64_t sequence = 0u;
    const char input[] = "DAK compute fabric";
    char output[64] = {0};
    DakCfJob job;
    DakCfResult result;
    uint32_t selected_id = 0u;
    dak_cf_registry_init(&registry);
    memset(&descriptor, 0, sizeof(descriptor));
    descriptor.device_id = 7u;
    descriptor.vendor_id = 0x1af4u;
    descriptor.product_id = 1u;
    descriptor.bus = DAK_CF_BUS_VIRTIO;
    descriptor.capabilities = DAK_CF_CAP_CPU_REFERENCE | DAK_CF_CAP_SIMD |
        DAK_CF_CAP_TENSOR | DAK_CF_CAP_INT8 | DAK_CF_CAP_PACKED_Q4 | DAK_CF_CAP_PACKED_Q6;
    descriptor.memory_bytes = UINT64_C(1) << 30;
    (void)strncpy(descriptor.name, "RCF reference provider", sizeof(descriptor.name) - 1u);
    descriptor.ops.abi_version = DAK_CF_ABI_VERSION;
    descriptor.ops.struct_size = (uint32_t)sizeof(DakCfProviderOps);
    descriptor.ops.submit = test_submit;
    descriptor.provider_context = &sequence;
    CHECK(dak_cf_register_device(&registry, &descriptor) == DAK_CF_OK);
    descriptor2 = descriptor;
    descriptor2.device_id = 3u;
    descriptor2.memory_bytes = UINT64_C(2) << 30;
    (void)strncpy(descriptor2.name, "RCF larger reference provider", sizeof(descriptor2.name) - 1u);
    CHECK(dak_cf_register_device(&registry, &descriptor2) == DAK_CF_OK);
    CHECK(dak_cf_select_device(&registry, DAK_CF_CAP_TENSOR | DAK_CF_CAP_INT8,
                               UINT64_C(512) << 20, &selected) == DAK_CF_OK);
    CHECK(selected != NULL && selected->device_id == 3u);
    memset(&job, 0, sizeof(job));
    job.abi_version = DAK_CF_ABI_VERSION;
    job.struct_size = (uint32_t)sizeof(job);
    job.operation = DAK_CF_JOB_COPY;
    job.tenant_id = 42u;
    job.required_capabilities = DAK_CF_CAP_TENSOR;
    job.input = input;
    job.input_bytes = sizeof(input);
    job.output = output;
    job.output_capacity = sizeof(output);
    CHECK(dak_cf_submit(&registry, &job, &result, &selected_id) == DAK_CF_OK);
    CHECK(selected_id == 3u && result.output_bytes == sizeof(input));
    CHECK(memcmp(input, output, sizeof(input)) == 0);
    return 0;
}

static int test_dma_and_policy(void)
{
    DakCfDeviceDescriptor device;
    DakCfSandboxPolicy policy;
    uint64_t handle = 0u;
    _Alignas(64) unsigned char dma_memory[64];
    memset(&device, 0, sizeof(device));
    device.capabilities = DAK_CF_CAP_DMA | DAK_CF_CAP_IOMMU;
    device.dma_alignment = 64u;
    device.ops.dma_map = test_dma_map;
    device.ops.dma_unmap = test_dma_unmap;
    CHECK(dak_cf_dma_map(&device, dma_memory, sizeof(dma_memory), &handle) == DAK_CF_OK);
    CHECK(handle == UINT64_C(0x1234));
    CHECK(dak_cf_dma_unmap(&device, handle) == DAK_CF_OK);
    memset(&policy, 0, sizeof(policy));
    policy.memory_limit_bytes = UINT64_C(64) << 20;
    policy.cpu_time_limit_ns = UINT64_C(1000000000);
    policy.maximum_processes = 4u;
    policy.maximum_open_files = 32u;
    policy.network_policy = DAK_CF_NETWORK_NONE;
    CHECK(dak_cf_validate_sandbox_policy(&policy) == DAK_CF_OK);
    policy.allow_device_dma = 1u;
    CHECK(dak_cf_validate_sandbox_policy(&policy) == DAK_CF_PERMISSION);
    policy.allowed_capabilities = DAK_CF_CAP_DMA;
    CHECK(dak_cf_validate_sandbox_policy(&policy) == DAK_CF_OK);
    return 0;
}

static int test_event_ring(void)
{
    DakCfEventRing ring;
    DakCfEvent events[DAK_CF_EVENT_CAPACITY];
    size_t i = 0u, count = 0u;
    dak_cf_event_ring_init(&ring);
    for (i = 0u; i < DAK_CF_EVENT_CAPACITY + 3u; ++i)
        CHECK(dak_cf_event_push(&ring, DAK_CF_EVENT_JOB_SUBMITTED, 9u, 2u, DAK_CF_OK) == DAK_CF_OK);
    CHECK(ring.dropped == 3u);
    count = dak_cf_event_snapshot(&ring, events, DAK_CF_EVENT_CAPACITY);
    CHECK(count == DAK_CF_EVENT_CAPACITY);
    CHECK(events[0].sequence == 4u);
    CHECK(events[count - 1u].sequence == DAK_CF_EVENT_CAPACITY + 3u);
    return 0;
}

int main(void)
{
    CHECK(test_registry_and_dispatch() == 0);
    CHECK(test_dma_and_policy() == 0);
    CHECK(test_event_ring() == 0);
    (void)puts("DAK Compute Fabric: all tests passed");
    return 0;
}
