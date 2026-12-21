#ifndef DAK_PROCESSOR_PLACEMENT_POLICY_H
#define DAK_PROCESSOR_PLACEMENT_POLICY_H

#include "dak/processor_control.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PROCESSOR_PLACEMENT_NO_PREFERENCE UINT32_MAX
#define DAK_PROCESSOR_MAX_CAPACITY 1024U
#define DAK_PROCESSOR_MAX_UTILIZATION_PERMILLE 1000U

typedef enum {
    DAK_PROCESSOR_CORE_UNKNOWN = 0,
    DAK_PROCESSOR_CORE_PERFORMANCE = 1,
    DAK_PROCESSOR_CORE_EFFICIENCY = 2
} DakProcessorCoreClass;

typedef enum {
    DAK_PROCESSOR_WORKLOAD_INTERACTIVE = 0,
    DAK_PROCESSOR_WORKLOAD_DEADLINE,
    DAK_PROCESSOR_WORKLOAD_THROUGHPUT,
    DAK_PROCESSOR_WORKLOAD_BACKGROUND,
    DAK_PROCESSOR_WORKLOAD_ENERGY_SAVING
} DakProcessorWorkloadClass;

typedef enum {
    DAK_PLACEMENT_OK = 0,
    DAK_PLACEMENT_INVALID_ARGUMENT,
    DAK_PLACEMENT_INVALID_TOPOLOGY,
    DAK_PLACEMENT_STALE_TELEMETRY,
    DAK_PLACEMENT_INVALID_TELEMETRY,
    DAK_PLACEMENT_NO_ELIGIBLE_CPU
} DakProcessorPlacementStatus;

typedef struct {
    uint32_t logical_id;
    uint32_t generation;
    uint16_t capacity;
    uint16_t utilization_permille;
    uint32_t thermal_headroom_millicelsius;
    uint32_t estimated_power_cost_mw;
    DakProcessorCoreClass core_class;
} DakProcessorCoreTelemetry;

typedef struct {
    DakProcessorWorkloadClass workload;
    uint64_t affinity_mask;
    uint16_t minimum_capacity;
    uint16_t maximum_utilization_permille;
    uint32_t minimum_thermal_headroom_millicelsius;
    uint32_t preferred_cpu_id;
} DakProcessorPlacementRequest;

typedef struct {
    uint32_t logical_id;
    uint32_t topology_generation;
    DakProcessorCoreClass core_class;
    uint16_t capacity;
    uint16_t utilization_permille;
    uint32_t thermal_headroom_millicelsius;
    uint32_t estimated_power_cost_mw;
    uint8_t preferred_cpu;
} DakProcessorPlacement;

DakProcessorPlacementStatus dak_processor_placement_select(
    const ReaperLogicalCpu *cpus,
    const DakProcessorCoreTelemetry *telemetry,
    size_t cpu_count,
    const DakProcessorTopology *topology,
    const DakProcessorPlacementRequest *request,
    DakProcessorPlacement *placement
);

const char *dak_processor_placement_status_name(DakProcessorPlacementStatus status);

#ifdef __cplusplus
}
#endif

#endif
