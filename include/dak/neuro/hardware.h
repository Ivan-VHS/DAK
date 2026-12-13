#ifndef DAK_NEURO_HARDWARE_H
#define DAK_NEURO_HARDWARE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NEURO_HARDWARE_ABI_MAJOR 1U
#define DAK_NEURO_HARDWARE_ABI_MINOR 0U
#define DAK_NEURO_MAX_FEATURES 64U
#define DAK_NEURO_MAX_TRACE_FRAMES 256U
#define DAK_NEURO_MAX_POWER_DEVICES 32U
#define DAK_NEURO_MAX_FUNCTION_TERMS 128U
#define DAK_NEURO_MAX_EXPONENT 64U
#define DAK_NEURO_MAX_SCALAR 1000000.0

typedef enum DakNeuroStatus {
    DAK_NEURO_OK = 0,
    DAK_NEURO_END,
    DAK_NEURO_INVALID_ARGUMENT,
    DAK_NEURO_OUT_OF_RANGE,
    DAK_NEURO_NUMERIC_OVERFLOW,
    DAK_NEURO_INCOMPATIBLE,
    DAK_NEURO_BUDGET_EXCEEDED
} DakNeuroStatus;

typedef struct DakNeuroPowerPlan {
    uint32_t struct_size;
    uint32_t multiply_steps;
    uint64_t result;
    uint8_t remote_eligible;
    uint8_t remote_transfer_performed;
    uint16_t reserved;
} DakNeuroPowerPlan;

typedef struct DakNeuroTraceFrame {
    uint64_t sequence;
    uint64_t state_digest;
} DakNeuroTraceFrame;

typedef struct DakNeuroAbiDescriptor {
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t architecture;
    uint8_t pointer_bits;
    uint8_t endianness;
    uint16_t calling_convention;
} DakNeuroAbiDescriptor;

const char *dak_neuro_status_name(DakNeuroStatus status);

/* Baseline subtraction with an optional noise deadband. */
DakNeuroStatus dak_neuro_cold_difference(
    double sample,
    double reference,
    double deadband,
    double *difference_out,
    bool *outside_deadband_out
);

/*
 * Bounded integer exponent plan. remote_opt_in only marks a task as eligible
 * for a separately implemented, consented transport. This function never
 * performs a remote transfer.
 */
DakNeuroStatus dak_neuro_cloud_power_plan(
    uint64_t base,
    uint32_t exponent,
    uint64_t result_limit,
    bool remote_opt_in,
    DakNeuroPowerPlan *plan_out
);

/*
 * One-dimensional conduction-path estimate:
 * Rth = path_length / (conductivity * cross_section).
 * This is not a heatsink/airflow or junction-temperature solver.
 */
DakNeuroStatus dak_neuro_copper_thermal_estimate(
    double power_w,
    double path_length_m,
    double cross_section_m2,
    double conductivity_w_mk,
    double *thermal_resistance_k_per_w_out,
    double *temperature_rise_k_out
);

/* I^2 * R trace heating and a caller-supplied current-rating comparison. */
DakNeuroStatus dak_neuro_pcb_load_assess(
    double current_a,
    double resistance_ohm,
    double rated_current_a,
    double *heat_w_out,
    double *load_ratio_out,
    bool *within_rating_out
);

/* Sum loads on one named supply rail; this does not pool separate rails. */
DakNeuroStatus dak_neuro_peripheral_power_sum(
    const double *device_watts,
    size_t device_count,
    double rail_limit_w,
    double *total_w_out,
    double *headroom_w_out,
    bool *within_limit_out
);

/* Returns a bounded 0..1 recommendation; it never changes clocks or voltage. */
DakNeuroStatus dak_neuro_boost_headroom(
    double thermal_headroom,
    double thermal_budget,
    double power_headroom,
    double power_budget,
    double scheduler_ratio,
    double *score_out
);

/* Compare required feature bits with a supplied available-feature mask. */
DakNeuroStatus dak_neuro_hardware_equivalence(
    uint64_t required_features,
    uint64_t available_features,
    uint64_t *missing_features_out,
    double *match_ratio_out
);

/* ABI major, ISA, pointer width, endianness and calling convention must match. */
DakNeuroStatus dak_neuro_system_equivalence(
    const DakNeuroAbiDescriptor *left,
    const DakNeuroAbiDescriptor *right,
    bool *compatible_out
);

/* Move a cursor over recorded snapshots; this cannot reverse live CPU state. */
DakNeuroStatus dak_neuro_debug_step(
    const DakNeuroTraceFrame *frames,
    size_t frame_count,
    size_t *cursor,
    int direction,
    DakNeuroTraceFrame *frame_out
);

/* Kahan-compensated weighted aggregation of bounded function outputs. */
DakNeuroStatus dak_neuro_function_sum(
    const double *values,
    const double *weights,
    size_t term_count,
    double *sum_out
);

/* Herfindahl-Hirschman provider concentration index, 0..10,000. */
DakNeuroStatus dak_neuro_monopoly_hhi(
    const double *market_shares,
    size_t provider_count,
    double *hhi_out
);

#ifdef __cplusplus
}
#endif

#endif
