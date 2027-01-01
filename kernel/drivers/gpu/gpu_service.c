#include "gpu_service.h"

#include <limits.h>
#include <string.h>

#define DUCK_GPU_USAGE_KNOWN (DUCK_GPU_USAGE_VERTEX | DUCK_GPU_USAGE_INDEX | \
                              DUCK_GPU_USAGE_STORAGE | DUCK_GPU_USAGE_UNIFORM | \
                              DUCK_GPU_USAGE_TRANSFER_SOURCE | \
                              DUCK_GPU_USAGE_TRANSFER_DESTINATION)

static int principal_valid(dak_capability_principal principal) {
    return principal.id != 0u && principal.generation != 0u;
}

static int principal_equal(dak_capability_principal left,
                           dak_capability_principal right) {
    return left.id == right.id && left.generation == right.generation;
}

static int device_handle_valid(duck_gpu_device_handle handle) {
    return handle.reserved == 0u &&
           handle.slot < DUCK_GPU_MAX_DEVICES &&
           handle.generation != 0u;
}

static int resource_handle_valid(duck_gpu_resource_handle handle) {
    return handle.reserved == 0u &&
           handle.slot < DUCK_GPU_MAX_RESOURCES &&
           handle.generation != 0u;
}

static int fence_handle_valid(duck_gpu_fence_handle handle) {
    return handle.reserved == 0u &&
           handle.slot < DUCK_GPU_MAX_FENCES &&
           handle.generation != 0u;
}

static duck_gpu_fence_slot *get_fence(
    duck_gpu_service *service,
    duck_gpu_fence_handle handle) {
    duck_gpu_fence_slot *slot;
    if (service == NULL || !fence_handle_valid(handle)) {
        return NULL;
    }
    slot = &service->fences[handle.slot];
    if (slot->active == 0u || slot->generation != handle.generation) {
        return NULL;
    }
    return slot;
}

static uint32_t find_free_fence_slot(const duck_gpu_service *service) {
    uint32_t i;
    for (i = 0u; i < DUCK_GPU_MAX_FENCES; ++i) {
        if (service->fences[i].active == 0u &&
            service->fences[i].generation != UINT64_MAX) {
            return i;
        }
    }
    return DUCK_GPU_MAX_FENCES;
}

static int device_info_valid(const duck_gpu_device_info *info) {
    if (info == NULL || info->stable_id == 0u || info->generation == 0u ||
        info->provider < (uint32_t)DUCK_GPU_PROVIDER_VULKAN ||
        info->provider > (uint32_t)DUCK_GPU_PROVIDER_HIP ||
        info->device_type < (uint32_t)DUCK_GPU_DEVICE_DISCRETE ||
        info->device_type > (uint32_t)DUCK_GPU_DEVICE_CPU_SOFTWARE ||
        info->feature_bits == 0u ||
        (info->feature_bits & ~(uint32_t)(
            DUCK_GPU_FEATURE_GRAPHICS | DUCK_GPU_FEATURE_COMPUTE |
            DUCK_GPU_FEATURE_PRESENT | DUCK_GPU_FEATURE_STORAGE |
            DUCK_GPU_FEATURE_COPY)) != 0u ||
        info->hardware_accelerated > 1u ||
        info->device_memory_bytes > (uint64_t)INT64_MAX ||
        info->name[0] == '\0' ||
        memchr(info->name, '\0', sizeof(info->name)) == NULL) {
        return 0;
    }
    if ((info->provider == (uint32_t)DUCK_GPU_PROVIDER_D3D12_WARP ||
         info->provider == (uint32_t)DUCK_GPU_PROVIDER_VULKAN_CPU ||
         info->provider == (uint32_t)DUCK_GPU_PROVIDER_CPU_SIMD) &&
        (info->hardware_accelerated != 0u ||
         info->device_type != (uint32_t)DUCK_GPU_DEVICE_CPU_SOFTWARE)) {
        return 0;
    }
    if (info->provider == (uint32_t)DUCK_GPU_PROVIDER_VULKAN &&
        (info->device_type == (uint32_t)DUCK_GPU_DEVICE_CPU_SOFTWARE ||
         ((info->device_type == (uint32_t)DUCK_GPU_DEVICE_DISCRETE ||
           info->device_type == (uint32_t)DUCK_GPU_DEVICE_INTEGRATED) &&
          info->hardware_accelerated == 0u))) {
        return 0;
    }
    if (info->provider == (uint32_t)DUCK_GPU_PROVIDER_D3D12 &&
        (info->device_type == (uint32_t)DUCK_GPU_DEVICE_CPU_SOFTWARE ||
         info->hardware_accelerated == 0u)) {
        return 0;
    }
    if (info->device_type == (uint32_t)DUCK_GPU_DEVICE_CPU_SOFTWARE &&
        info->hardware_accelerated != 0u) {
        return 0;
    }
    if ((info->provider == (uint32_t)DUCK_GPU_PROVIDER_CUDA ||
         info->provider == (uint32_t)DUCK_GPU_PROVIDER_HIP) &&
        (info->hardware_accelerated == 0u ||
         info->device_type == (uint32_t)DUCK_GPU_DEVICE_CPU_SOFTWARE ||
         (info->feature_bits & DUCK_GPU_FEATURE_COMPUTE) == 0u ||
         (info->feature_bits & DUCK_GPU_FEATURE_PRESENT) != 0u)) {
        return 0;
    }
    if (info->provider == (uint32_t)DUCK_GPU_PROVIDER_CPU_SIMD &&
        (info->feature_bits & (DUCK_GPU_FEATURE_GRAPHICS |
                               DUCK_GPU_FEATURE_COMPUTE)) == 0u) {
        return 0;
    }
    return 1;
}

static duck_gpu_status map_capability_status(dak_capability_status status) {
    switch (status) {
        case DAK_CAPABILITY_OK:
            return DUCK_GPU_OK;
        case DAK_CAPABILITY_ACCESS_DENIED:
        case DAK_CAPABILITY_RESOURCE_MISMATCH:
        case DAK_CAPABILITY_SCOPE_MISMATCH:
        case DAK_CAPABILITY_QUOTA_EXCEEDED:
            return DUCK_GPU_ACCESS_DENIED;
        case DAK_CAPABILITY_STALE_HANDLE:
        case DAK_CAPABILITY_EPOCH_MISMATCH:
        case DAK_CAPABILITY_EXPIRED:
            return DUCK_GPU_ACCESS_DENIED;
        case DAK_CAPABILITY_TABLE_FULL:
        case DAK_CAPABILITY_GENERATION_EXHAUSTED:
            return DUCK_GPU_CAPACITY;
        case DAK_CAPABILITY_SEQUENCE_MISMATCH:
        case DAK_CAPABILITY_SEQUENCE_EXHAUSTED:
            return DUCK_GPU_SEQUENCE;
        case DAK_CAPABILITY_NOT_INITIALIZED:
            return DUCK_GPU_NOT_INITIALIZED;
        default:
            return DUCK_GPU_INVALID_ARGUMENT;
    }
}

static dak_capability_handle to_capability_handle(
    dak_capability_handle handle) {
    return handle;
}

static duck_gpu_device_slot *get_device(
    duck_gpu_service *service,
    duck_gpu_device_handle handle) {
    duck_gpu_device_slot *slot;
    if (service == NULL || !device_handle_valid(handle)) {
        return NULL;
    }
    slot = &service->devices[handle.slot];
    if (slot->active == 0u || slot->generation != handle.generation ||
        slot->state != 1u) {
        return NULL;
    }
    return slot;
}

static duck_gpu_resource_slot *get_resource(
    duck_gpu_service *service,
    duck_gpu_resource_handle handle) {
    duck_gpu_resource_slot *slot;
    if (service == NULL || !resource_handle_valid(handle)) {
        return NULL;
    }
    slot = &service->resources[handle.slot];
    if (slot->active == 0u || slot->generation != handle.generation) {
        return NULL;
    }
    return slot;
}

static duck_gpu_status reserve_capability(
    duck_gpu_service *service,
    dak_capability_handle capability,
    dak_capability_principal caller,
    const duck_gpu_device_info *device,
    uint64_t rights,
    uint64_t sequence,
    uint64_t now,
    uint64_t range_bytes,
    dak_capability_ticket *ticket) {
    dak_capability_status result;
    if (service == NULL || service->capabilities == NULL ||
        device == NULL || ticket == NULL || !principal_valid(caller)) {
        return DUCK_GPU_INVALID_ARGUMENT;
    }
    result = dak_capability_reserve(
        service->capabilities,
        to_capability_handle(capability),
        caller,
        rights,
        (uint32_t)DAK_RESOURCE_GRAPHICS,
        device->stable_id,
        device->generation,
        0u,
        range_bytes,
        sequence,
        now,
        ticket
    );
    return map_capability_status(result);
}

static duck_gpu_status commit_capability(
    duck_gpu_service *service,
    dak_capability_ticket ticket,
    dak_capability_principal caller,
    uint64_t actual_bytes) {
    return map_capability_status(dak_capability_commit(
        service->capabilities, ticket, caller, actual_bytes));
}

static void abort_capability(
    duck_gpu_service *service,
    dak_capability_ticket ticket,
    dak_capability_principal caller) {
    (void)dak_capability_abort(service->capabilities, ticket, caller);
}

static uint32_t find_free_resource_slot(const duck_gpu_service *service) {
    uint32_t i;
    for (i = 0u; i < DUCK_GPU_MAX_RESOURCES; ++i) {
        if (service->resources[i].active == 0u &&
            service->resources[i].state != 2u &&
            service->resources[i].generation != UINT64_MAX) {
            return i;
        }
    }
    return DUCK_GPU_MAX_RESOURCES;
}

static int usage_supported(const duck_gpu_device_info *device,
                           uint32_t usage) {
    if (usage == 0u || (usage & ~DUCK_GPU_USAGE_KNOWN) != 0u) {
        return 0;
    }
    if ((usage & (DUCK_GPU_USAGE_VERTEX | DUCK_GPU_USAGE_INDEX)) != 0u &&
        (device->feature_bits & DUCK_GPU_FEATURE_GRAPHICS) == 0u) {
        return 0;
    }
    if ((usage & DUCK_GPU_USAGE_STORAGE) != 0u &&
        (device->feature_bits & DUCK_GPU_FEATURE_STORAGE) == 0u) {
        return 0;
    }
    if ((usage & DUCK_GPU_USAGE_UNIFORM) != 0u &&
        (device->feature_bits &
         (DUCK_GPU_FEATURE_GRAPHICS | DUCK_GPU_FEATURE_COMPUTE)) == 0u) {
        return 0;
    }
    if ((usage & (DUCK_GPU_USAGE_TRANSFER_SOURCE |
                  DUCK_GPU_USAGE_TRANSFER_DESTINATION)) != 0u &&
        (device->feature_bits & DUCK_GPU_FEATURE_COPY) == 0u) {
        return 0;
    }
    return 1;
}

duck_gpu_status duck_gpu_service_init(
    duck_gpu_service *service,
    dak_capability_ledger *capabilities,
    dak_capability_principal kernel_authority,
    const duck_gpu_host_ops *host) {
    if (service == NULL || capabilities == NULL ||
        !principal_valid(kernel_authority) || host == NULL ||
        host->copy_from_user == NULL || host->copy_to_user == NULL ||
        host->create_buffer == NULL || host->destroy_buffer == NULL ||
        host->submit_commands == NULL || host->wait_fence == NULL) {
        return DUCK_GPU_INVALID_ARGUMENT;
    }
    (void)memset(service, 0, sizeof(*service));
    service->version = DUCK_GPU_SERVICE_VERSION;
    service->authority = kernel_authority;
    service->capabilities = capabilities;
    service->host = *host;
    service->initialized = 1u;
    return DUCK_GPU_OK;
}

duck_gpu_status duck_gpu_service_publish_device(
    duck_gpu_service *service,
    dak_capability_principal caller,
    const duck_gpu_device_info *info,
    duck_gpu_device_handle *out_handle) {
    uint32_t i;
    if (service == NULL || service->initialized == 0u ||
        !principal_equal(caller, service->authority) ||
        !device_info_valid(info) || out_handle == NULL) {
        return DUCK_GPU_ACCESS_DENIED;
    }
    out_handle->slot = UINT32_MAX;
    out_handle->reserved = 0u;
    out_handle->generation = 0u;
    for (i = 0u; i < DUCK_GPU_MAX_DEVICES; ++i) {
        duck_gpu_device_slot *slot = &service->devices[i];
        if (slot->active == 0u) {
            if (slot->generation == UINT64_MAX) {
                slot->state = 2u;
                continue;
            }
            slot->generation += 1u;
            slot->info = *info;
            slot->state = 1u;
            slot->active = 1u;
            out_handle->slot = i;
            out_handle->generation = slot->generation;
            return DUCK_GPU_OK;
        }
    }
    return DUCK_GPU_CAPACITY;
}

duck_gpu_status duck_gpu_service_retire_device(
    duck_gpu_service *service,
    dak_capability_principal caller,
    duck_gpu_device_handle handle) {
    duck_gpu_device_slot *device;
    uint32_t i;
    if (service == NULL || service->initialized == 0u ||
        !principal_equal(caller, service->authority)) {
        return DUCK_GPU_ACCESS_DENIED;
    }
    device = get_device(service, handle);
    if (device == NULL) {
        return DUCK_GPU_STALE_DEVICE;
    }
    for (i = 0u; i < DUCK_GPU_MAX_RESOURCES; ++i) {
        const duck_gpu_resource_slot *resource = &service->resources[i];
        if (resource->active != 0u &&
            resource->device_slot == handle.slot &&
            resource->device_generation == handle.generation) {
            return DUCK_GPU_STATE;
        }
    }
    for (i = 0u; i < DUCK_GPU_MAX_FENCES; ++i) {
        const duck_gpu_fence_slot *fence = &service->fences[i];
        if (fence->active != 0u &&
            fence->device_slot == handle.slot &&
            fence->device_generation == handle.generation) {
            return DUCK_GPU_STATE;
        }
    }
    device->active = 0u;
    device->state = 0u;
    return DUCK_GPU_OK;
}

duck_gpu_status duck_gpu_service_create_buffer(
    duck_gpu_service *service,
    dak_capability_principal caller,
    dak_capability_handle capability,
    duck_gpu_device_handle device_handle,
    uint64_t sequence,
    uint64_t now,
    uint64_t size_bytes,
    uint32_t usage,
    duck_gpu_resource_handle *out_resource) {
    duck_gpu_device_slot *device;
    duck_gpu_resource_slot *resource;
    duck_gpu_resource_handle public_handle;
    uint32_t resource_index;
    uint64_t native_resource = 0u;
    dak_capability_ticket ticket;
    duck_gpu_status status;
    dak_capability_status cap_status;

    if (service == NULL || service->initialized == 0u ||
        !principal_valid(caller) || out_resource == NULL ||
        size_bytes == 0u || size_bytes > DUCK_GPU_MAX_RESOURCE_BYTES) {
        return DUCK_GPU_INVALID_ARGUMENT;
    }
    device = get_device(service, device_handle);
    if (device == NULL) {
        return DUCK_GPU_STALE_DEVICE;
    }
    if (!usage_supported(&device->info, usage)) {
        return DUCK_GPU_UNSUPPORTED;
    }
    if (device->info.device_memory_bytes != 0u &&
        size_bytes > device->info.device_memory_bytes) {
        return DUCK_GPU_BUDGET;
    }
    resource_index = find_free_resource_slot(service);
    if (resource_index >= DUCK_GPU_MAX_RESOURCES) {
        return DUCK_GPU_CAPACITY;
    }
    resource = &service->resources[resource_index];
    if (resource->generation == UINT64_MAX) {
        resource->state = 2u;
        return DUCK_GPU_CAPACITY;
    }

    status = reserve_capability(service, capability, caller, &device->info,
                                DAK_CAP_WRITE, sequence, now,
                                size_bytes, &ticket);
    if (status != DUCK_GPU_OK) {
        return status;
    }
    status = service->host.create_buffer(service->host.context,
                                         &device->info, size_bytes,
                                         usage, &native_resource);
    if (status != DUCK_GPU_OK || native_resource == 0u) {
        abort_capability(service, ticket, caller);
        return status == DUCK_GPU_OK ? DUCK_GPU_HOST_FAILURE : status;
    }

    resource->generation += 1u;
    resource->owner = caller;
    resource->device_slot = device_handle.slot;
    resource->device_generation = device_handle.generation;
    resource->native_resource = native_resource;
    resource->size_bytes = size_bytes;
    resource->usage = usage;
    resource->active = 1u;

    public_handle.slot = resource_index;
    public_handle.reserved = 0u;
    public_handle.generation = resource->generation;
    status = service->host.copy_to_user(service->host.context, caller,
                                        out_resource, &public_handle,
                                        sizeof(public_handle));
    if (status != DUCK_GPU_OK) {
        (void)service->host.destroy_buffer(service->host.context,
                                           &device->info, native_resource);
        resource->active = 0u;
        resource->native_resource = 0u;
        resource->size_bytes = 0u;
        resource->usage = 0u;
        abort_capability(service, ticket, caller);
        return DUCK_GPU_ACCESS_DENIED;
    }

    cap_status = dak_capability_commit(service->capabilities, ticket,
                                       caller, size_bytes);
    if (cap_status != DAK_CAPABILITY_OK) {
        (void)service->host.destroy_buffer(service->host.context,
                                           &device->info, native_resource);
        resource->active = 0u;
        resource->native_resource = 0u;
        resource->size_bytes = 0u;
        resource->usage = 0u;
        return map_capability_status(cap_status);
    }
    return DUCK_GPU_OK;
}

duck_gpu_status duck_gpu_service_destroy_buffer(
    duck_gpu_service *service,
    dak_capability_principal caller,
    dak_capability_handle capability,
    duck_gpu_resource_handle resource_handle,
    uint64_t sequence,
    uint64_t now) {
    duck_gpu_resource_slot *resource;
    duck_gpu_device_slot *device;
    dak_capability_ticket ticket;
    duck_gpu_status status;

    if (service == NULL || service->initialized == 0u ||
        !principal_valid(caller)) {
        return DUCK_GPU_INVALID_ARGUMENT;
    }
    resource = get_resource(service, resource_handle);
    if (resource == NULL) {
        return DUCK_GPU_STALE_RESOURCE;
    }
    if (!principal_equal(resource->owner, caller)) {
        return DUCK_GPU_ACCESS_DENIED;
    }
    {
        duck_gpu_device_handle device_handle = {
            resource->device_slot, 0u, resource->device_generation
        };
        device = get_device(service, device_handle);
    }
    if (device == NULL) {
        return DUCK_GPU_STALE_DEVICE;
    }
    status = reserve_capability(service, capability, caller, &device->info,
                                DAK_CAP_MANAGE, sequence, now, 0u, &ticket);
    if (status != DUCK_GPU_OK) {
        return status;
    }
    status = service->host.destroy_buffer(service->host.context,
                                          &device->info,
                                          resource->native_resource);
    if (status != DUCK_GPU_OK) {
        abort_capability(service, ticket, caller);
        return status;
    }
    status = commit_capability(service, ticket, caller, 0u);
    resource->active = 0u;
    resource->native_resource = 0u;
    resource->size_bytes = 0u;
    resource->usage = 0u;
    return status;
}

duck_gpu_status duck_gpu_service_submit(
    duck_gpu_service *service,
    dak_capability_principal caller,
    dak_capability_handle capability,
    duck_gpu_device_handle device_handle,
    const duck_gpu_resource_handle *resources,
    size_t resource_count,
    const void *commands,
    size_t command_bytes,
    uint64_t sequence,
    uint64_t now,
    duck_gpu_fence_handle *out_fence) {
    duck_gpu_device_slot *device;
    uint64_t native_resources[DUCK_GPU_MAX_SUBMIT_RESOURCES];
    duck_gpu_fence_handle public_fence;
    size_t i;
    uint32_t fence_slot;
    dak_capability_ticket ticket;
    duck_gpu_status status;
    uint64_t native_fence = 0u;

    if (service == NULL || service->initialized == 0u ||
        !principal_valid(caller) || resources == NULL ||
        resource_count == 0u || resource_count > DUCK_GPU_MAX_SUBMIT_RESOURCES ||
        commands == NULL || command_bytes == 0u ||
        command_bytes > DUCK_GPU_MAX_COMMAND_BYTES || out_fence == NULL) {
        return DUCK_GPU_INVALID_ARGUMENT;
    }
    device = get_device(service, device_handle);
    if (device == NULL) {
        return DUCK_GPU_STALE_DEVICE;
    }
    if ((device->info.feature_bits &
         (DUCK_GPU_FEATURE_GRAPHICS | DUCK_GPU_FEATURE_COMPUTE)) == 0u) {
        return DUCK_GPU_UNSUPPORTED;
    }
    fence_slot = find_free_fence_slot(service);
    if (fence_slot >= DUCK_GPU_MAX_FENCES) {
        return DUCK_GPU_CAPACITY;
    }

    status = service->host.copy_from_user(
        service->host.context, caller, service->resource_scratch,
        resources, resource_count * sizeof(service->resource_scratch[0]));
    if (status != DUCK_GPU_OK) {
        return DUCK_GPU_ACCESS_DENIED;
    }
    status = service->host.copy_from_user(
        service->host.context, caller, service->command_scratch,
        commands, command_bytes);
    if (status != DUCK_GPU_OK) {
        return DUCK_GPU_ACCESS_DENIED;
    }

    for (i = 0u; i < resource_count; ++i) {
        duck_gpu_resource_slot *resource =
            get_resource(service, service->resource_scratch[i]);
        if (resource == NULL) {
            return DUCK_GPU_STALE_RESOURCE;
        }
        if (!principal_equal(resource->owner, caller)) {
            return DUCK_GPU_ACCESS_DENIED;
        }
        if (resource->device_slot != device_handle.slot ||
            resource->device_generation != device_handle.generation) {
            return DUCK_GPU_STALE_DEVICE;
        }
        native_resources[i] = resource->native_resource;
    }
    status = reserve_capability(service, capability, caller, &device->info,
                                DAK_CAP_SUBMIT, sequence, now,
                                (uint64_t)command_bytes, &ticket);
    if (status != DUCK_GPU_OK) {
        return status;
    }
    status = service->host.submit_commands(
        service->host.context, &device->info,
        native_resources, resource_count, service->command_scratch,
        command_bytes, sequence, &native_fence
    );
    if (status != DUCK_GPU_OK || native_fence == 0u) {
        abort_capability(service, ticket, caller);
        return status == DUCK_GPU_OK ? DUCK_GPU_HOST_FAILURE : status;
    }
    status = commit_capability(service, ticket, caller,
                               (uint64_t)command_bytes);
    if (status != DUCK_GPU_OK) {
        (void)service->host.wait_fence(service->host.context,
                                       &device->info, native_fence,
                                       UINT64_C(1000000000));
        return status;
    }
    {
        duck_gpu_fence_slot *fence = &service->fences[fence_slot];
        fence->generation += 1u;
        if (fence->generation == 0u) {
            fence->generation = 1u;
        }
        fence->owner = caller;
        fence->device_slot = device_handle.slot;
        fence->device_generation = device_handle.generation;
        fence->native_fence = native_fence;
        fence->active = 1u;
        public_fence.slot = fence_slot;
        public_fence.reserved = 0u;
        public_fence.generation = fence->generation;
    }
    status = service->host.copy_to_user(service->host.context, caller,
                                        out_fence, &public_fence,
                                        sizeof(public_fence));
    if (status != DUCK_GPU_OK) {
        (void)service->host.wait_fence(service->host.context,
                                       &device->info, native_fence,
                                       UINT64_C(1000000000));
        service->fences[fence_slot].active = 0u;
        service->fences[fence_slot].native_fence = 0u;
        return DUCK_GPU_ACCESS_DENIED;
    }
    return DUCK_GPU_OK;
}

duck_gpu_status duck_gpu_service_wait_fence(
    duck_gpu_service *service,
    dak_capability_principal caller,
    dak_capability_handle capability,
    duck_gpu_device_handle device_handle,
    duck_gpu_fence_handle fence_handle,
    uint64_t sequence,
    uint64_t now,
    uint64_t timeout_ns) {
    duck_gpu_device_slot *device;
    duck_gpu_fence_slot *fence;
    dak_capability_ticket ticket;
    duck_gpu_status status;

    if (service == NULL || service->initialized == 0u ||
        !principal_valid(caller) || timeout_ns == 0u ||
        !fence_handle_valid(fence_handle)) {
        return DUCK_GPU_INVALID_ARGUMENT;
    }
    device = get_device(service, device_handle);
    if (device == NULL) {
        return DUCK_GPU_STALE_DEVICE;
    }
    fence = get_fence(service, fence_handle);
    if (fence == NULL) {
        return DUCK_GPU_STALE_RESOURCE;
    }
    if (!principal_equal(fence->owner, caller)) {
        return DUCK_GPU_ACCESS_DENIED;
    }
    if (fence->device_slot != device_handle.slot ||
        fence->device_generation != device_handle.generation) {
        return DUCK_GPU_STALE_DEVICE;
    }
    status = reserve_capability(service, capability, caller, &device->info,
                                DAK_CAP_OBSERVE, sequence, now, 0u, &ticket);
    if (status != DUCK_GPU_OK) {
        return status;
    }
    status = service->host.wait_fence(service->host.context,
                                      &device->info, fence->native_fence,
                                      timeout_ns);
    if (status != DUCK_GPU_OK) {
        abort_capability(service, ticket, caller);
        return status;
    }
    status = commit_capability(service, ticket, caller, 0u);
    if (status == DUCK_GPU_OK) {
        fence->active = 0u;
        fence->native_fence = 0u;
    }
    return status;
}

const char *duck_gpu_status_name(duck_gpu_status status) {
    switch (status) {
        case DUCK_GPU_OK: return "ok";
        case DUCK_GPU_INVALID_ARGUMENT: return "invalid_argument";
        case DUCK_GPU_NOT_INITIALIZED: return "not_initialized";
        case DUCK_GPU_ACCESS_DENIED: return "access_denied";
        case DUCK_GPU_STALE_DEVICE: return "stale_device";
        case DUCK_GPU_STALE_RESOURCE: return "stale_resource";
        case DUCK_GPU_DEVICE_UNAVAILABLE: return "device_unavailable";
        case DUCK_GPU_CAPACITY: return "capacity";
        case DUCK_GPU_BUDGET: return "budget";
        case DUCK_GPU_HOST_FAILURE: return "host_failure";
        case DUCK_GPU_SEQUENCE: return "sequence";
        case DUCK_GPU_UNSUPPORTED: return "unsupported";
        case DUCK_GPU_STATE: return "state";
        default: return "unknown";
    }
}
