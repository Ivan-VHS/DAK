#include "dak_compute_fabric.h"

#include <stdbool.h>
#include <string.h>

static unsigned bit_count_u64(uint64_t value)
{
    unsigned count = 0u;
    while (value != 0u) { value &= value - 1u; count += 1u; }
    return count;
}

static bool is_power_of_two(size_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

static bool valid_ops(const DakCfProviderOps *ops)
{
    return ops != NULL && ops->abi_version == DAK_CF_ABI_VERSION &&
           ops->struct_size >= sizeof(DakCfProviderOps);
}

void dak_cf_registry_init(DakCfRegistry *registry)
{
    if (registry != NULL) memset(registry, 0, sizeof(*registry));
}

DakCfStatus dak_cf_register_device(DakCfRegistry *registry,
                                   const DakCfDeviceDescriptor *descriptor)
{
    size_t i = 0u;
    if (registry == NULL || descriptor == NULL || descriptor->device_id == 0u ||
        descriptor->name[0] == '\0' || descriptor->memory_bytes == 0u ||
        descriptor->bus < DAK_CF_BUS_HOST || descriptor->bus > DAK_CF_BUS_GRAPHICS_API ||
        !valid_ops(&descriptor->ops)) return DAK_CF_INVALID_ARGUMENT;
    if (strlen(descriptor->name) >= DAK_CF_NAME_CAPACITY) return DAK_CF_INVALID_ARGUMENT;
    if ((descriptor->capabilities & DAK_CF_CAP_DMA) != 0u &&
        (!is_power_of_two(descriptor->dma_alignment) ||
         descriptor->ops.dma_map == NULL || descriptor->ops.dma_unmap == NULL))
        return DAK_CF_INVALID_ARGUMENT;
    for (i = 0u; i < registry->count; ++i)
        if (registry->devices[i].device_id == descriptor->device_id)
            return DAK_CF_INVALID_ARGUMENT;
    if (registry->count >= DAK_CF_MAX_DEVICES) return DAK_CF_CAPACITY;
    registry->devices[registry->count] = *descriptor;
    registry->devices[registry->count].name[DAK_CF_NAME_CAPACITY - 1u] = '\0';
    registry->count += 1u;
    return DAK_CF_OK;
}

DakCfStatus dak_cf_find_device(const DakCfRegistry *registry, uint32_t device_id,
                               const DakCfDeviceDescriptor **descriptor_out)
{
    size_t i = 0u;
    if (registry == NULL || descriptor_out == NULL || device_id == 0u)
        return DAK_CF_INVALID_ARGUMENT;
    for (i = 0u; i < registry->count; ++i) {
        if (registry->devices[i].device_id == device_id) {
            *descriptor_out = &registry->devices[i];
            return DAK_CF_OK;
        }
    }
    return DAK_CF_NOT_FOUND;
}

DakCfStatus dak_cf_select_device(const DakCfRegistry *registry,
                                 uint64_t required_capabilities,
                                 uint64_t minimum_memory_bytes,
                                 const DakCfDeviceDescriptor **descriptor_out)
{
    const DakCfDeviceDescriptor *best = NULL;
    unsigned best_score = 0u;
    size_t i = 0u;
    if (registry == NULL || descriptor_out == NULL) return DAK_CF_INVALID_ARGUMENT;
    *descriptor_out = NULL;
    for (i = 0u; i < registry->count; ++i) {
        const DakCfDeviceDescriptor *candidate = &registry->devices[i];
        unsigned score = 0u;
        if ((candidate->capabilities & required_capabilities) != required_capabilities ||
            candidate->memory_bytes < minimum_memory_bytes) continue;
        score = bit_count_u64(candidate->capabilities);
        if (best == NULL || score > best_score ||
            (score == best_score && candidate->memory_bytes > best->memory_bytes) ||
            (score == best_score && candidate->memory_bytes == best->memory_bytes &&
             candidate->device_id < best->device_id)) {
            best = candidate;
            best_score = score;
        }
    }
    if (best == NULL) return DAK_CF_NOT_FOUND;
    *descriptor_out = best;
    return DAK_CF_OK;
}

DakCfStatus dak_cf_submit(const DakCfRegistry *registry, const DakCfJob *job,
                          DakCfResult *result, uint32_t *selected_device_id)
{
    const DakCfDeviceDescriptor *device = NULL;
    DakCfStatus status = DAK_CF_OK;
    if (registry == NULL || job == NULL || result == NULL || selected_device_id == NULL ||
        job->abi_version != DAK_CF_ABI_VERSION || job->struct_size < sizeof(DakCfJob) ||
        job->operation == 0u || job->tenant_id == 0u ||
        (job->input_bytes != 0u && job->input == NULL) ||
        (job->output_capacity != 0u && job->output == NULL)) return DAK_CF_INVALID_ARGUMENT;
    if (job->input_bytes > job->output_capacity && job->operation == DAK_CF_JOB_COPY)
        return DAK_CF_CAPACITY;
    status = dak_cf_select_device(registry, job->required_capabilities, 0u, &device);
    if (status != DAK_CF_OK) return status;
    if (device->ops.submit == NULL) return DAK_CF_UNSUPPORTED;
    memset(result, 0, sizeof(*result));
    status = device->ops.submit(device->provider_context, job, result);
    if (status == DAK_CF_OK) *selected_device_id = device->device_id;
    return status;
}

DakCfStatus dak_cf_dma_map(const DakCfDeviceDescriptor *device, void *address,
                           size_t length, uint64_t *mapping_handle)
{
    if (device == NULL || address == NULL || length == 0u || mapping_handle == NULL)
        return DAK_CF_INVALID_ARGUMENT;
    if ((device->capabilities & (DAK_CF_CAP_DMA | DAK_CF_CAP_IOMMU)) !=
        (DAK_CF_CAP_DMA | DAK_CF_CAP_IOMMU)) return DAK_CF_PERMISSION;
    if (device->ops.dma_map == NULL || device->ops.dma_unmap == NULL)
        return DAK_CF_UNSUPPORTED;
    if (!is_power_of_two(device->dma_alignment)) return DAK_CF_INVALID_ARGUMENT;
    if (((uintptr_t)address & (uintptr_t)(device->dma_alignment - 1u)) != 0u ||
        (length & (device->dma_alignment - 1u)) != 0u) return DAK_CF_INVALID_ARGUMENT;
    return device->ops.dma_map(device->provider_context, address, length, mapping_handle);
}

DakCfStatus dak_cf_dma_unmap(const DakCfDeviceDescriptor *device, uint64_t mapping_handle)
{
    if (device == NULL || mapping_handle == 0u) return DAK_CF_INVALID_ARGUMENT;
    if ((device->capabilities & (DAK_CF_CAP_DMA | DAK_CF_CAP_IOMMU)) !=
        (DAK_CF_CAP_DMA | DAK_CF_CAP_IOMMU)) return DAK_CF_PERMISSION;
    if (device->ops.dma_unmap == NULL) return DAK_CF_UNSUPPORTED;
    return device->ops.dma_unmap(device->provider_context, mapping_handle);
}

DakCfStatus dak_cf_validate_sandbox_policy(const DakCfSandboxPolicy *policy)
{
    if (policy == NULL || policy->memory_limit_bytes == 0u ||
        policy->cpu_time_limit_ns == 0u || policy->maximum_processes == 0u ||
        policy->maximum_open_files == 0u ||
        policy->network_policy < DAK_CF_NETWORK_NONE ||
        policy->network_policy > DAK_CF_NETWORK_ALLOWLIST ||
        policy->allow_device_dma > 1u || policy->allow_host_filesystem > 1u)
        return DAK_CF_INVALID_ARGUMENT;
    if (policy->allow_device_dma != 0u &&
        (policy->allowed_capabilities & DAK_CF_CAP_DMA) == 0u) return DAK_CF_PERMISSION;
    return DAK_CF_OK;
}

void dak_cf_event_ring_init(DakCfEventRing *ring)
{
    if (ring != NULL) {
        memset(ring, 0, sizeof(*ring));
        ring->next_sequence = 1u;
    }
}

DakCfStatus dak_cf_event_push(DakCfEventRing *ring, DakCfEventType type,
                              uint32_t device_id, uint32_t tenant_id,
                              DakCfStatus status)
{
    size_t index = 0u;
    if (ring == NULL || type < DAK_CF_EVENT_DEVICE_REGISTERED ||
        type > DAK_CF_EVENT_DMA_UNMAPPED) return DAK_CF_INVALID_ARGUMENT;
    index = (ring->head + ring->count) % DAK_CF_EVENT_CAPACITY;
    if (ring->count == DAK_CF_EVENT_CAPACITY) {
        ring->head = (ring->head + 1u) % DAK_CF_EVENT_CAPACITY;
        ring->dropped += 1u;
        index = (ring->head + ring->count - 1u) % DAK_CF_EVENT_CAPACITY;
    } else ring->count += 1u;
    ring->events[index].sequence = ring->next_sequence++;
    ring->events[index].monotonic_hint = 0u;
    ring->events[index].type = (uint32_t)type;
    ring->events[index].device_id = device_id;
    ring->events[index].tenant_id = tenant_id;
    ring->events[index].status = (uint32_t)status;
    return DAK_CF_OK;
}

size_t dak_cf_event_snapshot(const DakCfEventRing *ring, DakCfEvent *output,
                             size_t output_capacity)
{
    size_t count = 0u, i = 0u;
    if (ring == NULL || output == NULL || output_capacity == 0u) return 0u;
    count = ring->count < output_capacity ? ring->count : output_capacity;
    for (i = 0u; i < count; ++i) {
        size_t index = (ring->head + ring->count - count + i) % DAK_CF_EVENT_CAPACITY;
        output[i] = ring->events[index];
    }
    return count;
}

const char *dak_cf_status_name(DakCfStatus status)
{
    switch (status) {
    case DAK_CF_OK: return "ok";
    case DAK_CF_INVALID_ARGUMENT: return "invalid_argument";
    case DAK_CF_CAPACITY: return "capacity";
    case DAK_CF_NOT_FOUND: return "not_found";
    case DAK_CF_PERMISSION: return "permission";
    case DAK_CF_UNSUPPORTED: return "unsupported";
    case DAK_CF_PROVIDER_ERROR: return "provider_error";
    default: return "unknown";
    }
}
