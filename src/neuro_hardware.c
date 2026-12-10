#include "dak/neuro/hardware.h"

#include <math.h>
#include <string.h>

static bool neuro_scalar_valid(double value) {
    return isfinite(value) && value >= -DAK_NEURO_MAX_SCALAR &&
           value <= DAK_NEURO_MAX_SCALAR;
}

static bool neuro_positive_finite(double value) {
    return isfinite(value) && value > 0.0 && value <= DAK_NEURO_MAX_SCALAR;
}

static unsigned neuro_popcount64(uint64_t value) {
    unsigned count = 0U;
    while (value != UINT64_C(0)) {
        value &= value - UINT64_C(1);
        ++count;
    }
    return count;
}

const char *dak_neuro_status_name(DakNeuroStatus status) {
    switch (status) {
    case DAK_NEURO_OK: return "ok";
    case DAK_NEURO_END: return "end";
    case DAK_NEURO_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_NEURO_OUT_OF_RANGE: return "out-of-range";
    case DAK_NEURO_NUMERIC_OVERFLOW: return "numeric-overflow";
    case DAK_NEURO_INCOMPATIBLE: return "incompatible";
    case DAK_NEURO_BUDGET_EXCEEDED: return "budget-exceeded";
    }
    return "unknown";
}

DakNeuroStatus dak_neuro_cold_difference(
    double sample,
    double reference,
    double deadband,
    double *difference_out,
    bool *outside_deadband_out
) {
    if (difference_out == NULL || outside_deadband_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }
    if (!neuro_scalar_valid(sample) || !neuro_scalar_valid(reference) ||
        !neuro_scalar_valid(deadband) || deadband < 0.0) {
        return DAK_NEURO_OUT_OF_RANGE;
    }

    const double difference = sample - reference;
    if (!neuro_scalar_valid(difference)) {
        return DAK_NEURO_NUMERIC_OVERFLOW;
    }

    const bool outside = difference < -deadband || difference > deadband;
    *difference_out = outside ? difference : 0.0;
    *outside_deadband_out = outside;
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_cloud_power_plan(
    uint64_t base,
    uint32_t exponent,
    uint64_t result_limit,
    bool remote_opt_in,
    DakNeuroPowerPlan *plan_out
) {
    if (plan_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }
    if (exponent > DAK_NEURO_MAX_EXPONENT || result_limit == 0U) {
        return DAK_NEURO_OUT_OF_RANGE;
    }

    uint64_t result = UINT64_C(1);
    for (uint32_t step = 0U; step < exponent; ++step) {
        if (base != 0U && result > result_limit / base) {
            return DAK_NEURO_BUDGET_EXCEEDED;
        }
        result *= base;
    }
    if (result > result_limit) {
        return DAK_NEURO_BUDGET_EXCEEDED;
    }

    DakNeuroPowerPlan plan = {
        .struct_size = (uint32_t)sizeof(DakNeuroPowerPlan),
        .multiply_steps = exponent,
        .result = result,
        .remote_eligible = remote_opt_in ? 1U : 0U,
        .remote_transfer_performed = 0U,
        .reserved = 0U
    };
    *plan_out = plan;
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_copper_thermal_estimate(
    double power_w,
    double path_length_m,
    double cross_section_m2,
    double conductivity_w_mk,
    double *thermal_resistance_k_per_w_out,
    double *temperature_rise_k_out
) {
    if (thermal_resistance_k_per_w_out == NULL ||
        temperature_rise_k_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }
    if (!neuro_scalar_valid(power_w) || power_w < 0.0 ||
        !neuro_positive_finite(path_length_m) ||
        !neuro_positive_finite(cross_section_m2) ||
        !neuro_positive_finite(conductivity_w_mk)) {
        return DAK_NEURO_OUT_OF_RANGE;
    }

    const double conductance = conductivity_w_mk * cross_section_m2;
    if (!isfinite(conductance) || conductance <= 0.0) {
        return DAK_NEURO_NUMERIC_OVERFLOW;
    }
    const double resistance = path_length_m / conductance;
    const double rise = power_w * resistance;
    if (!isfinite(resistance) || !isfinite(rise) ||
        resistance > DAK_NEURO_MAX_SCALAR || rise > DAK_NEURO_MAX_SCALAR) {
        return DAK_NEURO_NUMERIC_OVERFLOW;
    }

    *thermal_resistance_k_per_w_out = resistance;
    *temperature_rise_k_out = rise;
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_pcb_load_assess(
    double current_a,
    double resistance_ohm,
    double rated_current_a,
    double *heat_w_out,
    double *load_ratio_out,
    bool *within_rating_out
) {
    if (heat_w_out == NULL || load_ratio_out == NULL ||
        within_rating_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }
    if (!neuro_scalar_valid(current_a) || current_a < 0.0 ||
        !neuro_scalar_valid(resistance_ohm) || resistance_ohm < 0.0 ||
        !neuro_positive_finite(rated_current_a)) {
        return DAK_NEURO_OUT_OF_RANGE;
    }

    const double heat = current_a * current_a * resistance_ohm;
    const double ratio = current_a / rated_current_a;
    if (!isfinite(heat) || !isfinite(ratio) ||
        heat > DAK_NEURO_MAX_SCALAR || ratio > DAK_NEURO_MAX_SCALAR) {
        return DAK_NEURO_NUMERIC_OVERFLOW;
    }

    *heat_w_out = heat;
    *load_ratio_out = ratio;
    *within_rating_out = current_a <= rated_current_a;
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_peripheral_power_sum(
    const double *device_watts,
    size_t device_count,
    double rail_limit_w,
    double *total_w_out,
    double *headroom_w_out,
    bool *within_limit_out
) {
    if (device_watts == NULL || total_w_out == NULL ||
        headroom_w_out == NULL || within_limit_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }
    if (device_count == 0U || device_count > DAK_NEURO_MAX_POWER_DEVICES ||
        !neuro_positive_finite(rail_limit_w)) {
        return DAK_NEURO_OUT_OF_RANGE;
    }

    double total = 0.0;
    for (size_t index = 0U; index < device_count; ++index) {
        const double watts = device_watts[index];
        if (!neuro_scalar_valid(watts) || watts < 0.0) {
            return DAK_NEURO_OUT_OF_RANGE;
        }
        total += watts;
        if (!isfinite(total) || total > DAK_NEURO_MAX_SCALAR) {
            return DAK_NEURO_NUMERIC_OVERFLOW;
        }
    }

    *total_w_out = total;
    *headroom_w_out = rail_limit_w - total;
    *within_limit_out = total <= rail_limit_w;
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_boost_headroom(
    double thermal_headroom,
    double thermal_budget,
    double power_headroom,
    double power_budget,
    double scheduler_ratio,
    double *score_out
) {
    if (score_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }
    if (!neuro_scalar_valid(thermal_headroom) || thermal_headroom < 0.0 ||
        !neuro_positive_finite(thermal_budget) ||
        !neuro_scalar_valid(power_headroom) || power_headroom < 0.0 ||
        !neuro_positive_finite(power_budget) ||
        !neuro_scalar_valid(scheduler_ratio) ||
        scheduler_ratio < 0.0 || scheduler_ratio > 1.0) {
        return DAK_NEURO_OUT_OF_RANGE;
    }

    double score = thermal_headroom / thermal_budget;
    const double power_ratio = power_headroom / power_budget;
    if (power_ratio < score) {
        score = power_ratio;
    }
    if (scheduler_ratio < score) {
        score = scheduler_ratio;
    }
    if (score > 1.0) {
        score = 1.0;
    }

    *score_out = score;
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_hardware_equivalence(
    uint64_t required_features,
    uint64_t available_features,
    uint64_t *missing_features_out,
    double *match_ratio_out
) {
    if (missing_features_out == NULL || match_ratio_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }

    const uint64_t missing = required_features & ~available_features;
    const unsigned total = neuro_popcount64(required_features);
    const unsigned absent = neuro_popcount64(missing);
    const unsigned matched = total - absent;

    *missing_features_out = missing;
    *match_ratio_out = total == 0U ? 1.0 : (double)matched / (double)total;
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_system_equivalence(
    const DakNeuroAbiDescriptor *left,
    const DakNeuroAbiDescriptor *right,
    bool *compatible_out
) {
    if (left == NULL || right == NULL || compatible_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }

    const bool compatible =
        left->abi_major == right->abi_major &&
        left->architecture == right->architecture &&
        left->pointer_bits == right->pointer_bits &&
        left->endianness == right->endianness &&
        left->calling_convention == right->calling_convention;
    *compatible_out = compatible;
    return compatible ? DAK_NEURO_OK : DAK_NEURO_INCOMPATIBLE;
}

DakNeuroStatus dak_neuro_debug_step(
    const DakNeuroTraceFrame *frames,
    size_t frame_count,
    size_t *cursor,
    int direction,
    DakNeuroTraceFrame *frame_out
) {
    if (frames == NULL || cursor == NULL || frame_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }
    if (frame_count == 0U || frame_count > DAK_NEURO_MAX_TRACE_FRAMES ||
        *cursor > frame_count || (direction != -1 && direction != 1)) {
        return DAK_NEURO_OUT_OF_RANGE;
    }

    if (direction < 0) {
        if (*cursor == 0U) {
            return DAK_NEURO_END;
        }
        --(*cursor);
    } else {
        if (*cursor >= frame_count - 1U) {
            return DAK_NEURO_END;
        }
        ++(*cursor);
    }

    *frame_out = frames[*cursor];
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_function_sum(
    const double *values,
    const double *weights,
    size_t term_count,
    double *sum_out
) {
    if (values == NULL || weights == NULL || sum_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }
    if (term_count == 0U || term_count > DAK_NEURO_MAX_FUNCTION_TERMS) {
        return DAK_NEURO_OUT_OF_RANGE;
    }

    double total = 0.0;
    double compensation = 0.0;
    for (size_t index = 0U; index < term_count; ++index) {
        if (!neuro_scalar_valid(values[index]) ||
            !neuro_scalar_valid(weights[index])) {
            return DAK_NEURO_OUT_OF_RANGE;
        }
        const double term = values[index] * weights[index];
        if (!isfinite(term)) {
            return DAK_NEURO_NUMERIC_OVERFLOW;
        }
        const double adjusted = term - compensation;
        const double next_total = total + adjusted;
        compensation = (next_total - total) - adjusted;
        total = next_total;
        if (!neuro_scalar_valid(total)) {
            return DAK_NEURO_NUMERIC_OVERFLOW;
        }
    }

    *sum_out = total;
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_monopoly_hhi(
    const double *market_shares,
    size_t provider_count,
    double *hhi_out
) {
    if (market_shares == NULL || hhi_out == NULL) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }
    if (provider_count == 0U || provider_count > DAK_NEURO_MAX_FUNCTION_TERMS) {
        return DAK_NEURO_OUT_OF_RANGE;
    }

    double total_share = 0.0;
    double squared_share_sum = 0.0;
    for (size_t index = 0U; index < provider_count; ++index) {
        const double share = market_shares[index];
        if (!neuro_scalar_valid(share) || share < 0.0 || share > 1.0) {
            return DAK_NEURO_OUT_OF_RANGE;
        }
        total_share += share;
        squared_share_sum += share * share;
    }
    if (!isfinite(total_share) || total_share < 0.999 ||
        total_share > 1.001) {
        return DAK_NEURO_INVALID_ARGUMENT;
    }

    *hhi_out = squared_share_sum * 10000.0;
    return DAK_NEURO_OK;
}
