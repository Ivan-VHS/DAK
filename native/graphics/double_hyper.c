#include "dak/graphics/double_hyper.h"

#include <limits.h>
#include <string.h>

typedef struct DakDhPair {
    const DakDhDeviceEndpoint *first;
    const DakDhDeviceEndpoint *second;
    uint64_t first_units;
    uint64_t second_units;
    uint64_t score;
} DakDhPair;

static bool orchestrator_valid(const DakDhOrchestrator *orchestrator)
{
    return orchestrator != NULL &&
        orchestrator->abi_version == DAK_DH_ABI_VERSION &&
        orchestrator->struct_size == (uint32_t)sizeof(*orchestrator) &&
        orchestrator->device_count <= DAK_DH_MAX_DEVICES;
}

static bool endpoint_shape_valid(const DakDhDeviceEndpoint *endpoint)
{
    return endpoint != NULL &&
        endpoint->abi_version == DAK_DH_ABI_VERSION &&
        endpoint->struct_size == (uint32_t)sizeof(*endpoint) &&
        endpoint->device_id != 0U &&
        endpoint->runtime != NULL &&
        endpoint->measured_throughput_units > 0U &&
        endpoint->measured_throughput_units <= DAK_DH_MAX_THROUGHPUT_UNITS &&
        endpoint->usable_memory_bytes > 0U;
}

static bool endpoint_ready(const DakDhDeviceEndpoint *endpoint)
{
    const DakGpuRuntime *runtime;
    if (!endpoint_shape_valid(endpoint)) return false;
    runtime = endpoint->runtime;
    if (!runtime->initialized || runtime->device_lost ||
        !runtime->device.capabilities_verified ||
        runtime->device.queue_count == 0U ||
        runtime->device.max_texture_dimension == 0U) return false;
    if (runtime->device.dedicated_vram_bytes != 0U &&
        endpoint->usable_memory_bytes > runtime->device.dedicated_vram_bytes) return false;
    return true;
}

static uint64_t queue_feature(DakGpuQueueKind queue)
{
    if (queue == DAK_GPU_QUEUE_GRAPHICS) return DAK_GPU_FEATURE_GRAPHICS;
    if (queue == DAK_GPU_QUEUE_COMPUTE) return DAK_GPU_FEATURE_COMPUTE;
    return 0U;
}

static bool endpoint_supports(
    const DakDhDeviceEndpoint *endpoint,
    const DakDhWorkload *workload
)
{
    const uint64_t required = workload->required_feature_bits |
        DAK_GPU_FEATURE_COMMAND_QUEUES | queue_feature(workload->queue);
    return endpoint_ready(endpoint) &&
        dak_gpu_device_supports(endpoint->runtime, required);
}

static bool slice_fits_memory(
    const DakDhDeviceEndpoint *endpoint,
    const DakDhWorkload *workload,
    uint64_t work_units,
    uint64_t *scratch_bytes
)
{
    uint64_t required_bytes = 0U;
    if (scratch_bytes == NULL || !endpoint_ready(endpoint)) return false;
    if (workload->scratch_bytes_per_unit != 0U) {
        if (work_units > UINT64_MAX / workload->scratch_bytes_per_unit) return false;
        required_bytes = work_units * workload->scratch_bytes_per_unit;
    }
    if (required_bytes > endpoint->usable_memory_bytes) return false;
    *scratch_bytes = required_bytes;
    return true;
}

static const DakDhDeviceEndpoint *find_device(
    const DakDhOrchestrator *orchestrator,
    uint32_t device_id
)
{
    uint32_t index;
    for (index = 0U; index < orchestrator->device_count; ++index) {
        if (orchestrator->devices[index].device_id == device_id)
            return &orchestrator->devices[index];
    }
    return NULL;
}

static bool workload_valid(const DakDhWorkload *workload)
{
    return workload != NULL &&
        workload->abi_version == DAK_DH_ABI_VERSION &&
        workload->struct_size == (uint32_t)sizeof(*workload) &&
        workload->total_work_units > 0U &&
        workload->total_work_units <= DAK_DH_MAX_WORK_UNITS &&
        queue_feature(workload->queue) != 0U;
}

static bool pair_compatible(
    const DakDhDeviceEndpoint *first,
    const DakDhDeviceEndpoint *second,
    const DakDhWorkload *workload
)
{
    if (!endpoint_ready(first) || !endpoint_ready(second) || first == second)
        return false;
    if (first->device_id == second->device_id) return false;
    if (!first->provider_interop_verified || !second->provider_interop_verified ||
        first->interop_group == 0U ||
        first->interop_group != second->interop_group) return false;
    if (first->runtime->device.backend != second->runtime->device.backend) return false;
    if (!dak_gpu_device_supports(first->runtime, DAK_GPU_FEATURE_MULTI_GPU) ||
        !dak_gpu_device_supports(second->runtime, DAK_GPU_FEATURE_MULTI_GPU)) return false;
    if (workload->requires_peer_memory &&
        (!first->peer_memory_verified || !second->peer_memory_verified)) return false;
    return endpoint_supports(first, workload) &&
        endpoint_supports(second, workload);
}

static void order_pair_by_throughput(
    const DakDhDeviceEndpoint **first,
    const DakDhDeviceEndpoint **second
)
{
    const DakDhDeviceEndpoint *temporary;
    if ((*first)->measured_throughput_units < (*second)->measured_throughput_units ||
        ((*first)->measured_throughput_units == (*second)->measured_throughput_units &&
         (*first)->device_id > (*second)->device_id)) {
        temporary = *first;
        *first = *second;
        *second = temporary;
    }
}

static bool pair_is_better(const DakDhPair *candidate, const DakDhPair *current)
{
    if (current->first == NULL) return true;
    if (candidate->score != current->score) return candidate->score > current->score;
    if (candidate->first->device_id != current->first->device_id)
        return candidate->first->device_id < current->first->device_id;
    return candidate->second->device_id < current->second->device_id;
}

static DakDhPair find_best_pair(
    const DakDhOrchestrator *orchestrator,
    const DakDhWorkload *workload
)
{
    DakDhPair best;
    uint32_t first_index;
    (void)memset(&best, 0, sizeof(best));

    for (first_index = 0U; first_index < orchestrator->device_count; ++first_index) {
        uint32_t second_index;
        for (second_index = first_index + 1U;
             second_index < orchestrator->device_count;
             ++second_index) {
            const DakDhDeviceEndpoint *first = &orchestrator->devices[first_index];
            const DakDhDeviceEndpoint *second = &orchestrator->devices[second_index];
            DakDhPair candidate;
            uint64_t total_rate;
            uint64_t first_scratch;
            uint64_t second_scratch;

            if (!pair_compatible(first, second, workload)) continue;
            order_pair_by_throughput(&first, &second);
            total_rate = first->measured_throughput_units +
                second->measured_throughput_units;
            if (total_rate == 0U) continue;

            /* The ABI bounds make total_work_units * throughput fit uint64_t. */
            candidate.first_units =
                (workload->total_work_units * first->measured_throughput_units) /
                total_rate;
            if (candidate.first_units == 0U ||
                candidate.first_units >= workload->total_work_units) continue;
            candidate.second_units = workload->total_work_units - candidate.first_units;
            if (!slice_fits_memory(first, workload, candidate.first_units, &first_scratch) ||
                !slice_fits_memory(second, workload, candidate.second_units, &second_scratch))
                continue;

            candidate.first = first;
            candidate.second = second;
            candidate.score = total_rate;
            if (pair_is_better(&candidate, &best)) best = candidate;
        }
    }
    return best;
}

static const DakDhDeviceEndpoint *find_best_single(
    const DakDhOrchestrator *orchestrator,
    const DakDhWorkload *workload,
    uint64_t *scratch_bytes
)
{
    const DakDhDeviceEndpoint *best = NULL;
    uint64_t best_scratch = 0U;
    uint32_t index;

    for (index = 0U; index < orchestrator->device_count; ++index) {
        const DakDhDeviceEndpoint *candidate = &orchestrator->devices[index];
        uint64_t candidate_scratch = 0U;
        if (!endpoint_supports(candidate, workload) ||
            !slice_fits_memory(candidate, workload, workload->total_work_units,
                               &candidate_scratch)) continue;
        if (best == NULL ||
            candidate->measured_throughput_units > best->measured_throughput_units ||
            (candidate->measured_throughput_units == best->measured_throughput_units &&
             candidate->device_id < best->device_id)) {
            best = candidate;
            best_scratch = candidate_scratch;
        }
    }
    if (best != NULL && scratch_bytes != NULL) *scratch_bytes = best_scratch;
    return best;
}

DakDhStatus dak_dh_init(DakDhOrchestrator *orchestrator)
{
    if (orchestrator == NULL) return DAK_DH_INVALID_ARGUMENT;
    (void)memset(orchestrator, 0, sizeof(*orchestrator));
    orchestrator->abi_version = DAK_DH_ABI_VERSION;
    orchestrator->struct_size = (uint32_t)sizeof(*orchestrator);
    return DAK_DH_OK;
}

DakDhStatus dak_dh_register_device(
    DakDhOrchestrator *orchestrator,
    const DakDhDeviceEndpoint *endpoint
)
{
    uint32_t index;
    if (!orchestrator_valid(orchestrator) || !endpoint_shape_valid(endpoint))
        return DAK_DH_INVALID_ARGUMENT;
    if (!endpoint_ready(endpoint)) return DAK_DH_CAPABILITY_DENIED;
    for (index = 0U; index < orchestrator->device_count; ++index) {
        if (orchestrator->devices[index].device_id == endpoint->device_id)
            return DAK_DH_DUPLICATE_DEVICE;
    }
    if (orchestrator->device_count >= DAK_DH_MAX_DEVICES) return DAK_DH_CAPACITY;
    orchestrator->devices[orchestrator->device_count] = *endpoint;
    ++orchestrator->device_count;
    return DAK_DH_OK;
}

DakDhStatus dak_dh_unregister_device(
    DakDhOrchestrator *orchestrator,
    uint32_t device_id
)
{
    uint32_t index;
    if (!orchestrator_valid(orchestrator) || device_id == 0U)
        return DAK_DH_INVALID_ARGUMENT;
    for (index = 0U; index < orchestrator->device_count; ++index) {
        if (orchestrator->devices[index].device_id == device_id) {
            uint32_t move_index;
            for (move_index = index; move_index + 1U < orchestrator->device_count;
                 ++move_index) {
                orchestrator->devices[move_index] =
                    orchestrator->devices[move_index + 1U];
            }
            --orchestrator->device_count;
            (void)memset(&orchestrator->devices[orchestrator->device_count], 0,
                         sizeof(orchestrator->devices[0]));
            return DAK_DH_OK;
        }
    }
    return DAK_DH_NOT_FOUND;
}

DakDhStatus dak_dh_plan_workload(
    const DakDhOrchestrator *orchestrator,
    const DakDhWorkload *workload,
    DakDhPlan *plan
)
{
    const DakDhDeviceEndpoint *single;
    uint64_t single_scratch = 0U;
    if (!orchestrator_valid(orchestrator) || !workload_valid(workload) || plan == NULL)
        return DAK_DH_INVALID_ARGUMENT;

    (void)memset(plan, 0, sizeof(*plan));
    plan->abi_version = DAK_DH_ABI_VERSION;
    plan->struct_size = (uint32_t)sizeof(*plan);
    plan->total_work_units = workload->total_work_units;

    if (workload->allow_multi_gpu && workload->independent_chunks &&
        workload->total_work_units >= 2U) {
        const DakDhPair pair = find_best_pair(orchestrator, workload);
        if (pair.first != NULL && pair.second != NULL) {
            uint64_t first_scratch = 0U;
            uint64_t second_scratch = 0U;
            if (!slice_fits_memory(pair.first, workload, pair.first_units, &first_scratch) ||
                !slice_fits_memory(pair.second, workload, pair.second_units, &second_scratch))
                return DAK_DH_CAPACITY;
            plan->mode = DAK_DH_MODE_DOUBLE_HYPER;
            plan->slice_count = 2U;
            plan->device_count = 2U;
            plan->slices[0].device_id = pair.first->device_id;
            plan->slices[0].queue = workload->queue;
            plan->slices[0].work_offset = 0U;
            plan->slices[0].work_units = pair.first_units;
            plan->slices[0].scratch_bytes = first_scratch;
            plan->slices[1].device_id = pair.second->device_id;
            plan->slices[1].queue = workload->queue;
            plan->slices[1].work_offset = pair.first_units;
            plan->slices[1].work_units = pair.second_units;
            plan->slices[1].scratch_bytes = second_scratch;
            return DAK_DH_OK;
        }
    }

    single = find_best_single(orchestrator, workload, &single_scratch);
    if (single != NULL) {
        plan->mode = DAK_DH_MODE_SINGLE_GPU;
        plan->slice_count = 1U;
        plan->device_count = 1U;
        plan->slices[0].device_id = single->device_id;
        plan->slices[0].queue = workload->queue;
        plan->slices[0].work_offset = 0U;
        plan->slices[0].work_units = workload->total_work_units;
        plan->slices[0].scratch_bytes = single_scratch;
        return DAK_DH_OK;
    }

    if (workload->allow_cpu_fallback) {
        plan->mode = DAK_DH_MODE_CPU_FALLBACK;
        plan->cpu_fallback_required = true;
        return DAK_DH_OK;
    }
    return DAK_DH_CAPABILITY_DENIED;
}

DakDhStatus dak_dh_submit_plan(
    const DakDhOrchestrator *orchestrator,
    const DakDhPlan *plan,
    DakDhSubmitSliceFn submit_slice,
    void *user_data,
    DakDhDispatchReport *report
)
{
    uint64_t expected_offset = 0U;
    uint32_t index;
    if (report != NULL) {
        (void)memset(report, 0, sizeof(*report));
        report->failed_slice_index = UINT32_MAX;
        report->completion_is_provider_owned = true;
    }
    if (!orchestrator_valid(orchestrator) || plan == NULL || report == NULL ||
        plan->abi_version != DAK_DH_ABI_VERSION ||
        plan->struct_size != (uint32_t)sizeof(*plan)) return DAK_DH_INVALID_ARGUMENT;
    if (plan->mode == DAK_DH_MODE_CPU_FALLBACK && plan->cpu_fallback_required)
        return DAK_DH_CPU_FALLBACK_REQUIRED;
    if (submit_slice == NULL || plan->mode == DAK_DH_MODE_NONE ||
        plan->slice_count == 0U || plan->slice_count > DAK_DH_MAX_SLICES ||
        plan->device_count != plan->slice_count) return DAK_DH_INVALID_ARGUMENT;

    for (index = 0U; index < plan->slice_count; ++index) {
        const DakDhSlice *slice = &plan->slices[index];
        const DakDhDeviceEndpoint *device = find_device(orchestrator, slice->device_id);
        if (device == NULL || !endpoint_ready(device) ||
            slice->work_units == 0U || slice->work_offset != expected_offset ||
            slice->queue < DAK_GPU_QUEUE_GRAPHICS ||
            slice->queue > DAK_GPU_QUEUE_COPY ||
            expected_offset > plan->total_work_units ||
            slice->work_units > plan->total_work_units - expected_offset) {
            report->failed_slice_index = index;
            return DAK_DH_INVALID_ARGUMENT;
        }
        expected_offset += slice->work_units;
        if (submit_slice(user_data, device, slice) != 0) {
            report->failed_slice_index = index;
            return DAK_DH_CALLBACK_FAILED;
        }
        ++report->submitted_slices;
    }
    if (expected_offset != plan->total_work_units) return DAK_DH_INVALID_ARGUMENT;
    return DAK_DH_OK;
}

DakDhStatus dak_dh_make_compat_profile(
    const DakGpuDeviceInfo *source_device,
    uint32_t source_device_id,
    uint32_t current_generation_rank,
    uint32_t target_generation_rank,
    uint64_t target_feature_ceiling,
    uint64_t target_memory_ceiling_bytes,
    uint32_t target_texture_dimension,
    DakDhCompatProfile *profile
)
{
    uint32_t axis;
    if (source_device == NULL || profile == NULL || source_device_id == 0U ||
        current_generation_rank < 3U || target_generation_rank == 0U ||
        current_generation_rank - target_generation_rank != 2U ||
        target_feature_ceiling == 0U || target_memory_ceiling_bytes == 0U ||
        target_texture_dimension == 0U) return DAK_DH_INVALID_ARGUMENT;
    if (source_device->abi_version != DAK_GPU_ABI_VERSION ||
        source_device->struct_size != (uint32_t)sizeof(*source_device))
        return DAK_DH_ABI_MISMATCH;
    if (!source_device->capabilities_verified ||
        source_device->max_texture_dimension == 0U ||
        source_device->max_texture_dimension > DAK_GPU_MAX_TEXTURE_DIMENSION)
        return DAK_DH_CAPABILITY_DENIED;

    (void)memset(profile, 0, sizeof(*profile));
    profile->abi_version = DAK_DH_ABI_VERSION;
    profile->struct_size = (uint32_t)sizeof(*profile);
    profile->source_device_id = source_device_id;
    profile->current_generation_rank = current_generation_rank;
    profile->target_generation_rank = target_generation_rank;
    profile->feature_bits = source_device->feature_bits & target_feature_ceiling;
    profile->max_texture_dimension =
        source_device->max_texture_dimension < target_texture_dimension ?
        source_device->max_texture_dimension : target_texture_dimension;
    for (axis = 0U; axis < 3U; ++axis)
        profile->max_dispatch_groups[axis] = source_device->max_dispatch_groups[axis];
    profile->memory_limit_bytes =
        source_device->dedicated_vram_bytes == 0U ||
        target_memory_ceiling_bytes < source_device->dedicated_vram_bytes ?
        target_memory_ceiling_bytes : source_device->dedicated_vram_bytes;
    profile->profile_only = true;
    profile->allocates_memory = false;
    return DAK_DH_OK;
}

const char *dak_dh_status_name(DakDhStatus status)
{
    switch (status) {
        case DAK_DH_OK: return "ok";
        case DAK_DH_INVALID_ARGUMENT: return "invalid argument";
        case DAK_DH_ABI_MISMATCH: return "ABI mismatch";
        case DAK_DH_CAPABILITY_DENIED: return "capability denied";
        case DAK_DH_CAPACITY: return "capacity";
        case DAK_DH_NOT_FOUND: return "not found";
        case DAK_DH_DUPLICATE_DEVICE: return "duplicate device";
        case DAK_DH_CALLBACK_FAILED: return "provider callback failed";
        case DAK_DH_CPU_FALLBACK_REQUIRED: return "CPU fallback required";
        default: return "unknown Double-Hyper status";
    }
}
