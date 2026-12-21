#include "dak/placement_policy.h"

#include <string.h>

typedef struct {
    const DakProcessorCoreTelemetry *sample;
    uint32_t class_rank;
    uint8_t preferred;
} placement_candidate;

static uint64_t valid_cpu_mask(uint32_t cpu_count) {
    return cpu_count == DAK_PROCESSOR_MAX_LOGICAL_CPUS
        ? UINT64_MAX
        : ((UINT64_C(1) << cpu_count) - UINT64_C(1));
}

static const DakProcessorCoreTelemetry *find_sample(
    const DakProcessorCoreTelemetry *samples, size_t count, uint32_t logical_id
) {
    for (size_t index = 0U; index < count; ++index) {
        if (samples[index].logical_id == logical_id) return &samples[index];
    }
    return NULL;
}

static int workload_prefers_performance(DakProcessorWorkloadClass workload) {
    return workload == DAK_PROCESSOR_WORKLOAD_INTERACTIVE ||
           workload == DAK_PROCESSOR_WORKLOAD_DEADLINE ||
           workload == DAK_PROCESSOR_WORKLOAD_THROUGHPUT;
}

static int workload_prioritizes_capacity(DakProcessorWorkloadClass workload) {
    return workload == DAK_PROCESSOR_WORKLOAD_DEADLINE ||
           workload == DAK_PROCESSOR_WORKLOAD_THROUGHPUT;
}

static uint32_t core_class_rank(
    DakProcessorWorkloadClass workload, DakProcessorCoreClass core_class
) {
    if (core_class == DAK_PROCESSOR_CORE_UNKNOWN) return 1U;
    if (workload_prefers_performance(workload)) {
        return core_class == DAK_PROCESSOR_CORE_PERFORMANCE ? 0U : 2U;
    }
    return core_class == DAK_PROCESSOR_CORE_EFFICIENCY ? 0U : 2U;
}

static int candidate_is_better(
    const placement_candidate *candidate,
    const placement_candidate *current,
    DakProcessorWorkloadClass workload
) {
    const DakProcessorCoreTelemetry *left = candidate->sample;
    const DakProcessorCoreTelemetry *right = current->sample;

    if (candidate->class_rank != current->class_rank)
        return candidate->class_rank < current->class_rank;

    if (!workload_prefers_performance(workload) &&
        left->estimated_power_cost_mw != right->estimated_power_cost_mw) {
        return left->estimated_power_cost_mw < right->estimated_power_cost_mw;
    }

    if (workload_prioritizes_capacity(workload) && left->capacity != right->capacity)
        return left->capacity > right->capacity;

    if (left->utilization_permille != right->utilization_permille)
        return left->utilization_permille < right->utilization_permille;

    if (left->capacity != right->capacity)
        return left->capacity > right->capacity;

    if (left->thermal_headroom_millicelsius != right->thermal_headroom_millicelsius)
        return left->thermal_headroom_millicelsius > right->thermal_headroom_millicelsius;

    if (candidate->preferred != current->preferred)
        return candidate->preferred > current->preferred;

    return left->logical_id < right->logical_id;
}

static DakProcessorPlacementStatus validate_inputs(
    const ReaperLogicalCpu *cpus,
    const DakProcessorCoreTelemetry *telemetry,
    size_t cpu_count,
    const DakProcessorTopology *topology,
    const DakProcessorPlacementRequest *request,
    DakProcessorPlacement *placement
) {
    uint64_t seen = 0U;
    uint64_t expected;

    if (cpus == NULL || telemetry == NULL || topology == NULL ||
        request == NULL || placement == NULL || cpu_count == 0U ||
        cpu_count > DAK_PROCESSOR_MAX_LOGICAL_CPUS) {
        return DAK_PLACEMENT_INVALID_ARGUMENT;
    }

    if (dak_processor_topology_validate(cpus, cpu_count, topology) != DAK_PROCESSOR_OK)
        return DAK_PLACEMENT_INVALID_TOPOLOGY;

    if ((unsigned)request->workload > (unsigned)DAK_PROCESSOR_WORKLOAD_ENERGY_SAVING ||
        request->affinity_mask == 0U ||
        request->maximum_utilization_permille == 0U ||
        request->maximum_utilization_permille > DAK_PROCESSOR_MAX_UTILIZATION_PERMILLE ||
        request->minimum_capacity > DAK_PROCESSOR_MAX_CAPACITY ||
        (request->preferred_cpu_id != DAK_PROCESSOR_PLACEMENT_NO_PREFERENCE &&
         request->preferred_cpu_id >= topology->logical_cpu_count)) {
        return DAK_PLACEMENT_INVALID_ARGUMENT;
    }

    expected = valid_cpu_mask(topology->logical_cpu_count);
    if ((request->affinity_mask & ~expected) != 0U)
        return DAK_PLACEMENT_INVALID_ARGUMENT;

    for (size_t index = 0U; index < cpu_count; ++index) {
        const DakProcessorCoreTelemetry *sample = &telemetry[index];
        if (sample->logical_id >= topology->logical_cpu_count)
            return DAK_PLACEMENT_INVALID_TELEMETRY;
        const uint64_t bit = UINT64_C(1) << sample->logical_id;
        if ((seen & bit) != 0U) return DAK_PLACEMENT_INVALID_TELEMETRY;
        seen |= bit;
        if (sample->generation != topology->generation)
            return DAK_PLACEMENT_STALE_TELEMETRY;
        if (sample->capacity == 0U || sample->capacity > DAK_PROCESSOR_MAX_CAPACITY ||
            sample->utilization_permille > DAK_PROCESSOR_MAX_UTILIZATION_PERMILLE ||
            sample->estimated_power_cost_mw == 0U ||
            (unsigned)sample->core_class > (unsigned)DAK_PROCESSOR_CORE_EFFICIENCY) {
            return DAK_PLACEMENT_INVALID_TELEMETRY;
        }
    }

    if (seen != expected) return DAK_PLACEMENT_INVALID_TELEMETRY;

    for (size_t index = 0U; index < cpu_count; ++index) {
        if (find_sample(telemetry, cpu_count, cpus[index].logical_id) == NULL)
            return DAK_PLACEMENT_INVALID_TELEMETRY;
    }

    return DAK_PLACEMENT_OK;
}

DakProcessorPlacementStatus dak_processor_placement_select(
    const ReaperLogicalCpu *cpus,
    const DakProcessorCoreTelemetry *telemetry,
    size_t cpu_count,
    const DakProcessorTopology *topology,
    const DakProcessorPlacementRequest *request,
    DakProcessorPlacement *placement
) {
    const DakProcessorPlacementStatus validation = validate_inputs(
        cpus, telemetry, cpu_count, topology, request, placement
    );
    if (validation != DAK_PLACEMENT_OK) return validation;

    placement_candidate best;
    int found = 0;
    memset(&best, 0, sizeof(best));

    for (size_t index = 0U; index < cpu_count; ++index) {
        const ReaperLogicalCpu *cpu = &cpus[index];
        const DakProcessorCoreTelemetry *sample = find_sample(
            telemetry, cpu_count, cpu->logical_id
        );
        if (sample == NULL || cpu->state != REAPER_CPU_ONLINE) continue;
        if ((request->affinity_mask & (UINT64_C(1) << cpu->logical_id)) == 0U)
            continue;
        if (sample->capacity < request->minimum_capacity ||
            sample->utilization_permille > request->maximum_utilization_permille ||
            sample->thermal_headroom_millicelsius <
                request->minimum_thermal_headroom_millicelsius) {
            continue;
        }

        placement_candidate candidate;
        candidate.sample = sample;
        candidate.class_rank = core_class_rank(request->workload, sample->core_class);
        candidate.preferred = (uint8_t)(
            request->preferred_cpu_id != DAK_PROCESSOR_PLACEMENT_NO_PREFERENCE &&
            request->preferred_cpu_id == cpu->logical_id
        );

        if (!found || candidate_is_better(&candidate, &best, request->workload)) {
            best = candidate;
            found = 1;
        }
    }

    if (!found) return DAK_PLACEMENT_NO_ELIGIBLE_CPU;

    placement->logical_id = best.sample->logical_id;
    placement->topology_generation = topology->generation;
    placement->core_class = best.sample->core_class;
    placement->capacity = best.sample->capacity;
    placement->utilization_permille = best.sample->utilization_permille;
    placement->thermal_headroom_millicelsius =
        best.sample->thermal_headroom_millicelsius;
    placement->estimated_power_cost_mw = best.sample->estimated_power_cost_mw;
    placement->preferred_cpu = best.preferred;
    return DAK_PLACEMENT_OK;
}

const char *dak_processor_placement_status_name(DakProcessorPlacementStatus status) {
    switch (status) {
    case DAK_PLACEMENT_OK: return "ok";
    case DAK_PLACEMENT_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_PLACEMENT_INVALID_TOPOLOGY: return "invalid-topology";
    case DAK_PLACEMENT_STALE_TELEMETRY: return "stale-telemetry";
    case DAK_PLACEMENT_INVALID_TELEMETRY: return "invalid-telemetry";
    case DAK_PLACEMENT_NO_ELIGIBLE_CPU: return "no-eligible-cpu";
    default: return "unknown-status";
    }
}
