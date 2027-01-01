#include "gpu_service.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint64_t next_resource;
    uint64_t last_fence;
    uint32_t create_calls;
    uint32_t destroy_calls;
    uint32_t submit_calls;
    uint32_t wait_calls;
} fake_gpu_host;

static duck_gpu_status fake_copy_from_user(
    void *context, dak_capability_principal caller,
    void *kernel_destination, const void *user_source, size_t bytes) {
    (void)context;
    if (caller.id == 0u || caller.generation == 0u ||
        kernel_destination == NULL || user_source == NULL || bytes == 0u) {
        return DUCK_GPU_ACCESS_DENIED;
    }
    (void)memcpy(kernel_destination, user_source, bytes);
    return DUCK_GPU_OK;
}

static duck_gpu_status fake_copy_to_user(
    void *context, dak_capability_principal caller,
    void *user_destination, const void *kernel_source, size_t bytes) {
    (void)context;
    if (caller.id == 0u || caller.generation == 0u ||
        user_destination == NULL || kernel_source == NULL || bytes == 0u) {
        return DUCK_GPU_ACCESS_DENIED;
    }
    (void)memcpy(user_destination, kernel_source, bytes);
    return DUCK_GPU_OK;
}

static duck_gpu_status fake_create_buffer(
    void *context, const duck_gpu_device_info *device,
    uint64_t size_bytes, uint32_t usage, uint64_t *native_resource) {
    fake_gpu_host *host = (fake_gpu_host *)context;
    if (host == NULL || device == NULL || size_bytes == 0u ||
        usage == 0u || native_resource == NULL) {
        return DUCK_GPU_INVALID_ARGUMENT;
    }
    host->create_calls += 1u;
    host->next_resource += 1u;
    *native_resource = host->next_resource;
    return DUCK_GPU_OK;
}

static duck_gpu_status fake_destroy_buffer(
    void *context, const duck_gpu_device_info *device,
    uint64_t native_resource) {
    fake_gpu_host *host = (fake_gpu_host *)context;
    if (host == NULL || device == NULL || native_resource == 0u) {
        return DUCK_GPU_INVALID_ARGUMENT;
    }
    host->destroy_calls += 1u;
    return DUCK_GPU_OK;
}

static duck_gpu_status fake_submit(
    void *context, const duck_gpu_device_info *device,
    const uint64_t *resources, size_t resource_count,
    const void *commands, size_t command_bytes,
    uint64_t sequence, uint64_t *fence_id) {
    fake_gpu_host *host = (fake_gpu_host *)context;
    if (host == NULL || device == NULL || resources == NULL ||
        resource_count == 0u || commands == NULL ||
        command_bytes == 0u || sequence == 0u || fence_id == NULL) {
        return DUCK_GPU_INVALID_ARGUMENT;
    }
    host->submit_calls += 1u;
    host->last_fence = 900u + host->submit_calls;
    *fence_id = host->last_fence;
    return DUCK_GPU_OK;
}

static duck_gpu_status fake_wait_fence(
    void *context, const duck_gpu_device_info *device,
    uint64_t fence_id, uint64_t timeout_ns) {
    fake_gpu_host *host = (fake_gpu_host *)context;
    if (host == NULL || device == NULL || fence_id == 0u ||
        timeout_ns == 0u) {
        return DUCK_GPU_INVALID_ARGUMENT;
    }
    assert(fence_id == host->last_fence);
    host->wait_calls += 1u;
    return DUCK_GPU_OK;
}

static void test_capability_gated_gpu_lifecycle(void) {
    dak_capability_ledger ledger;
    dak_capability_principal authority = {1u, 1u};
    dak_capability_principal owner = {2u, 7u};
    dak_capability_principal attacker = {3u, 1u};
    dak_capability_grant grant;
    dak_capability_handle capability;
    duck_gpu_service service;
    duck_gpu_host_ops host_ops;
    fake_gpu_host host = {0};
    duck_gpu_device_info info;
    duck_gpu_device_info hip_info;
    duck_gpu_device_info invalid_hip_info;
    duck_gpu_device_handle device;
    duck_gpu_resource_handle resource;
    duck_gpu_fence_handle fence;
    const uint8_t commands[16] = {
        1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u,
        9u, 10u, 11u, 12u, 13u, 14u, 15u, 16u
    };
    duck_gpu_resource_handle submit_resources[1];
    const duck_gpu_fence_handle zero_fence = {0u, 0u, 0u};

    assert(dak_capability_ledger_init(&ledger, 1u, authority, NULL) ==
           DAK_CAPABILITY_OK);
    (void)memset(&grant, 0, sizeof(grant));
    grant.resource_type = (uint32_t)DAK_RESOURCE_GRAPHICS;
    grant.object_id = 77u;
    grant.object_generation = 4u;
    grant.rights = DAK_CAP_WRITE | DAK_CAP_MANAGE |
                   DAK_CAP_SUBMIT | DAK_CAP_OBSERVE;
    grant.range_begin = 0u;
    grant.range_end = UINT64_C(1048576);
    grant.byte_quota = UINT64_C(1048576);
    grant.operation_quota = 32u;
    grant.expires_at = 10000u;
    assert(dak_capability_issue_root(&ledger, authority, owner, &grant,
                                     1u, &capability) == DAK_CAPABILITY_OK);

    (void)memset(&host_ops, 0, sizeof(host_ops));
    host_ops.copy_from_user = fake_copy_from_user;
    host_ops.copy_to_user = fake_copy_to_user;
    host_ops.create_buffer = fake_create_buffer;
    host_ops.destroy_buffer = fake_destroy_buffer;
    host_ops.submit_commands = fake_submit;
    host_ops.wait_fence = fake_wait_fence;
    host_ops.context = &host;
    assert(duck_gpu_service_init(&service, &ledger, authority,
                                 &host_ops) == DUCK_GPU_OK);

    (void)memset(&info, 0, sizeof(info));
    info.stable_id = 77u;
    info.generation = 4u;
    info.provider = DUCK_GPU_PROVIDER_VULKAN;
    info.device_type = DUCK_GPU_DEVICE_DISCRETE;
    info.feature_bits = DUCK_GPU_FEATURE_GRAPHICS |
                        DUCK_GPU_FEATURE_COMPUTE |
                        DUCK_GPU_FEATURE_PRESENT |
                        DUCK_GPU_FEATURE_STORAGE |
                        DUCK_GPU_FEATURE_COPY;
    info.hardware_accelerated = 1u;
    info.device_memory_bytes = UINT64_C(8589934592);
    (void)snprintf(info.name, sizeof(info.name), "%s", "Fake Vulkan adapter");
    assert(duck_gpu_service_publish_device(&service, authority,
                                           &info, &device) == DUCK_GPU_OK);

    /* AMD HIP is a compute-only physical provider, not a display backend. */
    (void)memset(&hip_info, 0, sizeof(hip_info));
    hip_info.stable_id = 78u;
    hip_info.generation = 1u;
    hip_info.provider = DUCK_GPU_PROVIDER_HIP;
    hip_info.device_type = DUCK_GPU_DEVICE_DISCRETE;
    hip_info.feature_bits = DUCK_GPU_FEATURE_COMPUTE |
                            DUCK_GPU_FEATURE_STORAGE |
                            DUCK_GPU_FEATURE_COPY;
    hip_info.hardware_accelerated = 1u;
    hip_info.device_memory_bytes = UINT64_C(8589934592);
    (void)snprintf(hip_info.name, sizeof(hip_info.name), "%s",
                   "Fake AMD HIP adapter");
    {
        duck_gpu_device_handle hip_device;
        assert(duck_gpu_service_publish_device(&service, authority,
                                               &hip_info, &hip_device) ==
               DUCK_GPU_OK);
    }
    invalid_hip_info = hip_info;
    invalid_hip_info.stable_id = 79u;
    invalid_hip_info.feature_bits |= DUCK_GPU_FEATURE_PRESENT;
    {
        duck_gpu_device_handle invalid_device;
        assert(duck_gpu_service_publish_device(&service, authority,
                                               &invalid_hip_info,
                                               &invalid_device) ==
               DUCK_GPU_ACCESS_DENIED);
    }

    assert(duck_gpu_service_create_buffer(
        &service, owner, capability, device, 1u, 2u, 4096u,
        DUCK_GPU_USAGE_VERTEX | DUCK_GPU_USAGE_STORAGE |
        DUCK_GPU_USAGE_TRANSFER_DESTINATION, &resource) == DUCK_GPU_OK);
    assert(host.create_calls == 1u);

    /* A process cannot use another process's resource even with its own identity. */
    assert(duck_gpu_service_destroy_buffer(
        &service, attacker, capability, resource, 2u, 3u) ==
        DUCK_GPU_ACCESS_DENIED);

    submit_resources[0] = resource;
    assert(duck_gpu_service_submit(
        &service, attacker, capability, device, submit_resources, 1u,
        commands, sizeof(commands), 2u, 3u, &fence) ==
        DUCK_GPU_ACCESS_DENIED);

    /* Stale resource generations are rejected before the host callback. */
    {
        duck_gpu_resource_handle stale = resource;
        stale.generation += 1u;
        submit_resources[0] = stale;
        assert(duck_gpu_service_submit(
            &service, owner, capability, device, submit_resources, 1u,
            commands, sizeof(commands), 2u, 3u, &fence) ==
            DUCK_GPU_STALE_RESOURCE);
    }

    submit_resources[0] = resource;
    assert(duck_gpu_service_submit(
        &service, owner, capability, device, submit_resources, 1u,
        commands, sizeof(commands), 2u, 3u, &fence) == DUCK_GPU_OK);
    assert(host.submit_calls == 1u);
    assert(fence.slot < DUCK_GPU_MAX_FENCES);
    assert(fence.generation != 0u);

    /* The fence is service-owned and cannot be waited by another process. */
    assert(duck_gpu_service_wait_fence(
        &service, attacker, capability, device, fence, 3u, 4u,
        UINT64_C(1000000000)) == DUCK_GPU_ACCESS_DENIED);
    assert(duck_gpu_service_wait_fence(
        &service, owner, capability, device, fence, 3u, 4u,
        UINT64_C(1000000000)) == DUCK_GPU_OK);
    assert(host.wait_calls == 1u);
    assert(duck_gpu_service_wait_fence(
        &service, owner, capability, device, fence, 4u, 5u,
        UINT64_C(1000000000)) == DUCK_GPU_STALE_RESOURCE);

    /* Oversized commands fail closed before capability reservation/host dispatch. */
    assert(duck_gpu_service_submit(
        &service, owner, capability, device, submit_resources, 1u,
        commands, DUCK_GPU_MAX_COMMAND_BYTES + 1u, 4u, 5u, &fence) ==
        DUCK_GPU_INVALID_ARGUMENT);
    assert(host.submit_calls == 1u);

    assert(duck_gpu_service_destroy_buffer(
        &service, owner, capability, resource, 4u, 5u) == DUCK_GPU_OK);
    assert(host.destroy_calls == 1u);
    assert(duck_gpu_service_destroy_buffer(
        &service, owner, capability, resource, 5u, 6u) ==
        DUCK_GPU_STALE_RESOURCE);

    assert(duck_gpu_service_retire_device(&service, authority, device) ==
           DUCK_GPU_OK);
    assert(duck_gpu_service_create_buffer(
        &service, owner, capability, device, 5u, 6u, 1024u,
        DUCK_GPU_USAGE_STORAGE, &resource) == DUCK_GPU_STALE_DEVICE);

    assert(duck_gpu_service_wait_fence(
        &service, owner, capability, device, zero_fence, 5u, 6u,
        UINT64_C(1000000000)) == DUCK_GPU_INVALID_ARGUMENT);
}

static void test_provider_truth_and_stale_device_handle(void) {
    dak_capability_ledger ledger;
    dak_capability_principal authority = {1u, 1u};
    dak_capability_principal owner = {2u, 1u};
    dak_capability_grant grant;
    dak_capability_handle capability;
    duck_gpu_service service;
    duck_gpu_host_ops ops;
    fake_gpu_host host = {0};
    duck_gpu_device_info info;
    duck_gpu_device_handle device;

    assert(dak_capability_ledger_init(&ledger, 1u, authority, NULL) ==
           DAK_CAPABILITY_OK);
    (void)memset(&grant, 0, sizeof(grant));
    grant.resource_type = (uint32_t)DAK_RESOURCE_GRAPHICS;
    grant.object_id = 8u;
    grant.object_generation = 1u;
    grant.rights = DAK_CAP_WRITE | DAK_CAP_MANAGE | DAK_CAP_SUBMIT |
                   DAK_CAP_OBSERVE;
    grant.range_begin = 0u;
    grant.range_end = 4096u;
    grant.byte_quota = 4096u;
    grant.operation_quota = 8u;
    grant.expires_at = 1000u;
    assert(dak_capability_issue_root(&ledger, authority, owner, &grant,
                                     1u, &capability) == DAK_CAPABILITY_OK);
    (void)capability;
    (void)memset(&ops, 0, sizeof(ops));
    ops.copy_from_user = fake_copy_from_user;
    ops.copy_to_user = fake_copy_to_user;
    ops.create_buffer = fake_create_buffer;
    ops.destroy_buffer = fake_destroy_buffer;
    ops.submit_commands = fake_submit;
    ops.wait_fence = fake_wait_fence;
    ops.context = &host;
    assert(duck_gpu_service_init(&service, &ledger, authority, &ops) ==
           DUCK_GPU_OK);
    (void)memset(&info, 0, sizeof(info));
    info.stable_id = 8u;
    info.generation = 1u;
    info.provider = DUCK_GPU_PROVIDER_D3D12_WARP;
    info.device_type = DUCK_GPU_DEVICE_CPU_SOFTWARE;
    info.feature_bits = DUCK_GPU_FEATURE_GRAPHICS | DUCK_GPU_FEATURE_PRESENT;
    info.hardware_accelerated = 1u;
    (void)snprintf(info.name, sizeof(info.name), "%s", "Invalid WARP device");
    assert(duck_gpu_service_publish_device(&service, authority, &info, &device) ==
           DUCK_GPU_ACCESS_DENIED);

    info.hardware_accelerated = 0u;
    (void)snprintf(info.name, sizeof(info.name), "%s", "Microsoft WARP");
    assert(duck_gpu_service_publish_device(&service, authority, &info, &device) ==
           DUCK_GPU_OK);
    {
        duck_gpu_device_handle stale = device;
        stale.generation += 1u;
        assert(duck_gpu_service_retire_device(&service, authority, stale) ==
               DUCK_GPU_STALE_DEVICE);
    }
}

int main(void) {
    test_capability_gated_gpu_lifecycle();
    test_provider_truth_and_stale_device_handle();
    puts("Duck GPU service capability and lifecycle tests passed.");
    return 0;
}
