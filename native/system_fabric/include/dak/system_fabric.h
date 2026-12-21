#ifndef DAK_SYSTEM_FABRIC_H
#define DAK_SYSTEM_FABRIC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_FABRIC_MAX_DEVICES 32U
#define DAK_FABRIC_MAX_PARTICIPANTS 64U
#define DAK_FABRIC_MAX_DEBUG_EVENTS 128U
#define DAK_FABRIC_CPU_REGISTER_COUNT 16U

typedef enum {
    DAK_FABRIC_OK = 0,
    DAK_FABRIC_INVALID_ARGUMENT,
    DAK_FABRIC_INVALID_STATE,
    DAK_FABRIC_ACCESS_DENIED,
    DAK_FABRIC_UNSUPPORTED,
    DAK_FABRIC_OVERFLOW,
    DAK_FABRIC_OVER_BUDGET,
    DAK_FABRIC_OUTPUT_TOO_SMALL
} DakFabricStatus;

typedef struct {
    uint32_t cpu_id;
    uint64_t generation;
    uint64_t instruction_pointer;
    uint64_t flags;
    uint64_t registers[DAK_FABRIC_CPU_REGISTER_COUNT];
} DakFabricCpuState;

/* Restores a previous, adjacent checkpoint into a host-side state object.
 * A privileged architecture backend must perform the actual context restore. */
DakFabricStatus dak_fabric_cpu_reverse_step(
    const DakFabricCpuState *current,
    const DakFabricCpuState *previous,
    int cpu_quiescent,
    int rollback_capability,
    DakFabricCpuState *restored
);

typedef struct {
    uint64_t timestamp_ns;
    int32_t cpu_millicelsius;
    int32_t gpu_millicelsius;
    int32_t board_millicelsius;
} DakFabricThermalSample;

typedef struct {
    uint64_t elapsed_ns;
    int64_t cpu_delta_millicelsius;
    int64_t gpu_delta_millicelsius;
    int64_t board_delta_millicelsius;
} DakFabricThermalDelta;

/* Differential measurement: after - before. Negative values mean cooling. */
DakFabricStatus dak_fabric_cold_difference(
    const DakFabricThermalSample *before,
    const DakFabricThermalSample *after,
    DakFabricThermalDelta *delta
);

typedef struct {
    uint64_t value;
    uint64_t local_estimate_ns;
    uint64_t cloud_estimate_ns;
    uint64_t network_latency_ns;
    uint8_t cloud_available;
    uint8_t recommend_cloud;
} DakFabricExponentPlan;

/* Calculates a checked integer power and makes an advisory offload decision.
 * It does not perform network I/O or submit work to a cloud provider. */
DakFabricStatus dak_fabric_plan_exponent(
    uint64_t base,
    uint32_t exponent,
    uint64_t local_estimate_ns,
    uint64_t cloud_estimate_ns,
    uint64_t network_latency_ns,
    int cloud_available,
    DakFabricExponentPlan *plan
);

typedef struct {
    int32_t ambient_millicelsius;
    int32_t temperature_limit_millicelsius;
    uint32_t package_power_milliwatts;
    uint32_t copper_thermal_resistance_millicelsius_per_watt;
    int32_t estimated_temperature_millicelsius;
    uint32_t thermal_headroom_millicelsius;
} DakFabricCopperThermalEstimate;

/* Uses a measured/modelled copper heatsink thermal resistance. It does not
 * switch on or physically install a heatsink. */
DakFabricStatus dak_fabric_estimate_copper_cooling(
    int32_t ambient_millicelsius,
    int32_t temperature_limit_millicelsius,
    uint32_t package_power_milliwatts,
    uint32_t copper_thermal_resistance_millicelsius_per_watt,
    DakFabricCopperThermalEstimate *estimate
);

typedef struct {
    uint32_t current_milliamps;
    uint32_t resistance_microohms;
    uint32_t loss_limit_milliwatts;
    uint64_t estimated_loss_milliwatts;
    uint8_t within_limit;
} DakFabricPcbLoad;

/* Estimates I^2R trace loss from supplied telemetry/model inputs. */
DakFabricStatus dak_fabric_analyze_pcb_load(
    uint32_t current_milliamps,
    uint32_t resistance_microohms,
    uint32_t loss_limit_milliwatts,
    DakFabricPcbLoad *load
);

typedef struct {
    uint32_t device_id;
    uint32_t measured_power_milliwatts;
} DakFabricPeripheralPower;

typedef struct {
    uint64_t total_power_milliwatts;
    uint64_t budget_headroom_milliwatts;
    uint32_t device_count;
    uint8_t within_budget;
} DakFabricPowerSummary;

/* Sums measured draw for budgeting only. This does not join power rails,
 * transfer energy between devices or modify a PCIe link. */
DakFabricStatus dak_fabric_sum_peripheral_power(
    const DakFabricPeripheralPower *devices,
    size_t device_count,
    uint64_t system_power_budget_milliwatts,
    DakFabricPowerSummary *summary
);

typedef struct {
    uint32_t requested_extra_milliwatts;
    uint32_t maximum_extra_milliwatts;
    uint32_t thermal_headroom_millicelsius;
    uint32_t minimum_thermal_headroom_millicelsius;
    uint64_t power_headroom_milliwatts;
    uint8_t driver_supports_boost;
    uint8_t os_policy_allows_boost;
    uint8_t hardware_fault;
    uint32_t granted_extra_milliwatts;
} DakFabricBoostDecision;

/* Advisory burst grant. Any real frequency/voltage change still belongs to a
 * separate, capability-gated platform adapter with hardware safety limits. */
DakFabricStatus dak_fabric_decide_boost(
    DakFabricBoostDecision *decision
);

/* Common capability intersection describes the safe shared feature set; it
 * does not claim that different devices have equal performance. */
DakFabricStatus dak_fabric_common_hardware_capabilities(
    const uint64_t *device_capabilities,
    size_t device_count,
    uint64_t *common_capabilities
);

/* Deterministic weighted fair-share distribution. The sum of grants equals
 * total_units; remainder units are assigned in stable input order. */
DakFabricStatus dak_fabric_equal_system_share(
    uint64_t total_units,
    const uint32_t *weights,
    size_t participant_count,
    uint64_t *grants
);

typedef struct {
    uint64_t sequence;
    uint64_t timestamp_ns;
    uint32_t cpu_id;
    uint16_t subsystem;
    uint16_t event_code;
    uint8_t severity;
    uint64_t detail_a;
    uint64_t detail_b;
} DakFabricDebugEvent;

typedef struct {
    DakFabricDebugEvent events[DAK_FABRIC_MAX_DEBUG_EVENTS];
    uint64_t next_sequence;
    size_t next_index;
    size_t count;
} DakFabricDebugLog;

void dak_fabric_debug_log_init(DakFabricDebugLog *log);
DakFabricStatus dak_fabric_debug_log_push(
    DakFabricDebugLog *log,
    const DakFabricDebugEvent *event
);
DakFabricStatus dak_fabric_debug_log_read(
    const DakFabricDebugLog *log,
    uint64_t after_sequence,
    DakFabricDebugEvent *events,
    size_t event_capacity,
    size_t *events_written
);

typedef struct {
    int64_t value;
    uint32_t weight;
} DakFabricFunctionTerm;

/* Weighted function accumulator with checked signed arithmetic. */
DakFabricStatus dak_fabric_accumulate_functions(
    const DakFabricFunctionTerm *terms,
    size_t term_count,
    int64_t *result
);

typedef struct {
    uint64_t owner_id;
    uint64_t held_time_ns;
    uint64_t waiting_time_ns;
    uint64_t contended_acquisitions;
    uint8_t monopolized;
} DakFabricMonopolyState;

/* Tracks one owner/resource pair. Use a separate state per resource and reset
 * the state when ownership changes; no lock is acquired by this function. */
DakFabricStatus dak_fabric_accumulate_monopoly(
    DakFabricMonopolyState *state,
    uint64_t owner_id,
    uint64_t additional_held_time_ns,
    uint64_t additional_waiting_time_ns,
    uint64_t minimum_hold_time_ns,
    uint16_t monopoly_threshold_basis_points
);

const char *dak_fabric_status_name(DakFabricStatus status);

#ifdef __cplusplus
}
#endif

#endif
