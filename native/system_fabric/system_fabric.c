#include "dak/system_fabric.h"

#include <limits.h>
#include <string.h>

static int add_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == NULL || left > UINT64_MAX - right) return 0;
    *result = left + right;
    return 1;
}

static int multiply_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == NULL || (right != 0U && left > UINT64_MAX / right)) return 0;
    *result = left * right;
    return 1;
}

static int add_i64(int64_t left, int64_t right, int64_t *result) {
    if (result == NULL ||
        (right > 0 && left > INT64_MAX - right) ||
        (right < 0 && left < INT64_MIN - right)) return 0;
    *result = left + right;
    return 1;
}

DakFabricStatus dak_fabric_cpu_reverse_step(
    const DakFabricCpuState *current,
    const DakFabricCpuState *previous,
    int cpu_quiescent,
    int rollback_capability,
    DakFabricCpuState *restored
) {
    if (current == NULL || previous == NULL || restored == NULL)
        return DAK_FABRIC_INVALID_ARGUMENT;
    if (current->cpu_id != previous->cpu_id || current->generation == 0U ||
        previous->generation == UINT64_MAX ||
        previous->generation + UINT64_C(1) != current->generation)
        return DAK_FABRIC_INVALID_STATE;
    if (!cpu_quiescent || !rollback_capability)
        return DAK_FABRIC_ACCESS_DENIED;
    *restored = *previous;
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_cold_difference(
    const DakFabricThermalSample *before,
    const DakFabricThermalSample *after,
    DakFabricThermalDelta *delta
) {
    if (before == NULL || after == NULL || delta == NULL)
        return DAK_FABRIC_INVALID_ARGUMENT;
    if (after->timestamp_ns <= before->timestamp_ns)
        return DAK_FABRIC_INVALID_STATE;

    delta->elapsed_ns = after->timestamp_ns - before->timestamp_ns;
    delta->cpu_delta_millicelsius =
        (int64_t)after->cpu_millicelsius - (int64_t)before->cpu_millicelsius;
    delta->gpu_delta_millicelsius =
        (int64_t)after->gpu_millicelsius - (int64_t)before->gpu_millicelsius;
    delta->board_delta_millicelsius =
        (int64_t)after->board_millicelsius - (int64_t)before->board_millicelsius;
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_plan_exponent(
    uint64_t base,
    uint32_t exponent,
    uint64_t local_estimate_ns,
    uint64_t cloud_estimate_ns,
    uint64_t network_latency_ns,
    int cloud_available,
    DakFabricExponentPlan *plan
) {
    if (plan == NULL || exponent > 63U || cloud_available < 0 || cloud_available > 1)
        return DAK_FABRIC_INVALID_ARGUMENT;

    uint64_t value = UINT64_C(1);
    for (uint32_t i = 0U; i < exponent; ++i) {
        if (!multiply_u64(value, base, &value)) return DAK_FABRIC_OVERFLOW;
    }

    uint64_t cloud_total = 0U;
    if (!add_u64(cloud_estimate_ns, network_latency_ns, &cloud_total))
        return DAK_FABRIC_OVERFLOW;

    plan->value = value;
    plan->local_estimate_ns = local_estimate_ns;
    plan->cloud_estimate_ns = cloud_estimate_ns;
    plan->network_latency_ns = network_latency_ns;
    plan->cloud_available = (uint8_t)cloud_available;
    plan->recommend_cloud = (uint8_t)(cloud_available != 0 &&
                                      cloud_total < local_estimate_ns);
    return DAK_FABRIC_OK;
}

DakFabricStatus ÿÿÿ­}É¥}ÍÑ¥µÑ}½ÁÁÉ}½½±¥¹ (¥¹ÐÌÉ}Ðµ¥¹Ñ}µ¥±±¥±Í¥ÕÌ°(¥¹ÐÌÉ}ÐÑµÁÉÑÕÉ}±¥µ¥Ñ}µ¥±±¥±Í¥ÕÌ°(Õ¥¹ÐÌÉ}ÐÁ­}Á½ÝÉ}µ¥±±¥ÝÑÑÌ°(Õ¥¹ÐÌÉ}Ð½ÁÁÉ}Ñ¡Éµ±}ÉÍ¥ÍÑ¹}µ¥±±¥±Í¥ÕÍ}ÁÉ}ÝÑÐ°(­É¥½ÁÁÉQ¡Éµ±ÍÑ¥µÑ©ÍÑ¥µÑ(¤ì(¥¡ÍÑ¥µÑôô9U10ñðÑµÁÉÑÕÉ}±¥µ¥Ñ}µ¥±±¥±Í¥ÕÌðôµ¥¹Ñ}µ¥±±¥±Í¥ÕÌñð(½ÁÁÉ}Ñ¡Éµ±}ÉÍ¥ÍÑ¹}µ¥±±¥±Í¥ÕÍ}ÁÉ}ÝÑÐôôÁTñð(½ÁÁÉ}Ñ¡Éµ±}ÉÍ¥ÍÑ¹}µ¥±±¥±Í¥ÕÍ}ÁÉ}Ýÿÿÿtt > UINT32_C(1000000))
        return DAK_FABRIC_INVALID_ARGUMENT;

    uint64_t product = 0U;
    if (!multiply_u64((uint64_t)package_power_milliwatts,
                      (uint64_t)copper_thermal_resistance_millicelsius_per_watt,
                      &product)) return DAK_FABRIC_OVERFLOW;
    const uint64_t rise_millicelsius = product / UINT64_C(1000);
    if (rise_millicelsius > (uint64_t)INT32_MAX ||
        ambient_millicelsius > INT32_MAX - (int32_t)rise_millicelsius)
        return DAK_FABRIC_OVERFLOW;

    const int32_t predicted = ambient_millicelsius + (int32_t)rise_millicelsius;
    estimate->ambient_millicelsius = ambient_millicelsius;
    estimate->temperature_limit_millicelsius = temperature_limit_millicelsius;
    estimate->package_power_milliwatts = package_power_milliwatts;
    estimate->copper_thermal_resistance_millicelsius_per_watt =
        copper_thermal_resistance_millicelsius_per_watt;
    estimate->estimated_temperature_millicelsius = predicted;
    estimate->thermal_headroom_millicelsius =
        predicted >= temperature_limit_millicelsius
            ? 0U
            : (uint32_t)(temperature_limit_millicelsius - predicted);
    return predicted >= temperature_limit_millicelsius
        ? DAK_FABRIC_OVER_BUDGET
        : DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_analyze_pcb_load(
    uint32_t current_milliamps,
    uint32_t resistance_microohms,
    uint32_t loss_limit_milliwatts,
    DakFabricPcbLoad *load
) {
    if (load == NULL || current_milliamps == 0U || resistance_microohms == 0U ||
        loss_limit_milliwatts == 0U || current_milliamps > UINT32_C(1000000))
        return DAK_FABRIC_INVALID_ARGUMENT;

    uint64_t current_squared = 0U;
    uint64_t power_product = 0U;
    if (!multiply_u64(current_milliamps, current_milliamps, &current_squared) ||
        !multiply_u64(current_squared, resistance_microohms, &power_product))
        return DAK_FABRIC_OVERFLOW;

    const uint64_t loss_milliwatts = power_product / UINT64_C(1000000000);
    load->current_milliamps = current_milliamps;
    load->resistance_microohms = resistance_microohms;
    load->loss_limit_milliwatts = loss_limit_milliwatts;
    load->estimated_loss_milliwatts = loss_milliwatts;
    load->within_limit = (uint8_t)(loss_milliwatts <= loss_limit_milliwatts);
    return load->within_limit != 0U ? DAK_FABRIC_OK : DAK_FABRIC_OVER_BUDGET;
}

DakFabricStatus dak_fabric_sum_peripheral_power(
    const DakFabricPeripheralPower *devices,
    size_t device_count,
    uint64_t system_power_budget_milliwatts,
    DakFabricPowerSummary *summary
) {
    if (summary == NULL || devices == NULL || device_count == 0U ||
        device_count > DAK_FABRIC_MAX_DEVICES || system_power_budget_milliwatts == 0U)
        return DAK_FABRIC_INVALID_ARGUMENT;

    uint64_t total = 0U;
    for (size_t i = 0U; i < device_count; ++i) {
        if (devices[i].device_id == 0U) return DAK_FABRIC_INVALID_ARGUMENT;
        for (size_t j = 0U; j < i; ++j) {
            if (devices[i].device_id == devices[j].device_id)
                return DAK_FABRIC_INVALID_STATE;
        }
        if (!add_u64(total, devices[i].measured_power_milliwatts, &total))
            return DAK_FABRIC_OVERFLOW;
    }

    summary->total_power_milliwatts = total;
    summary->budget_headroom_milliwatts =
        total >= system_power_budget_milliwatts
            ? 0U : system_power_budget_milliwatts - total;
    summary->device_count = (uint32_t)device_count;
    summary->within_budget = (uint8_t)(total <= system_power_budget_milliwatts);
    return summary->within_budget != 0U ? DAK_FABRIC_OK : DAK_FABRIC_OVER_BUDGET;
}

DakFabricStatus dak_fabric_decide_boost(DakFabricBoostDecision *decision) {
 >requested_extra_milliwatts == 0U ||
        decision->maximum_extra_milliwatts == 0U ||
        decision->minimum_thermal_headroom_millicelsius == 0U)
        return DAK_FABRIC_INVALID_ARGUMENT;

    decision->granted_extra_milliwatts = 0U;
    if (decision->hardware_fault != 0U ||
        decision->driver_supports_boost == 0U ||
        decision->os_policy_allows_boost == 0U ||
        decision->thermal_headroom_millicelsius <
            decision->minimum_thermal_headroom_millicelsius ||
        decision->power_headroom_milliwatts == 0U)
        return DAK_FABRIC_ACCESS_DENIED;

    uint64_t grant = decision->requested_extra_milliwatts;
    if (grant > decision->maximum_extra_milliwatts)
        grant = decision->maximum_extra_milliwatts;
    if (grant > decision->power_headroom_milliwatts)
        grant = decision->power_headroom_milliwatts;
    if (grant == 0U || grant > UINT32_MAX) return DAK_FABRIC_OVERFLOW;
    decision->granted_extra_milliwatts = (uint32_t)grant;
    return DAK_FABRIC_OK;
}

DakFabricStatus ÿÿÿ­}É¥}½µµ½¹}¡ÉÝÉ}Á¥±¥Ñ¥Ì (½¹ÍÐÕ¥¹ÐØÑ}Ð©Ù¥}Á¥±¥Ñ¥Ì°(Í¥é}ÐÙ¥}½Õ¹Ð°(Õ¥¹ÐØÑ}Ð©½µµ½¹}Á¥±¥Ñ¥Ì(¤ì(¥¡Ù¥}Á¥±¥Ñ¥Ìôô9U10ñð½µµ½¹}Á¥±¥Ñ¥Ìôô9U10ñð(Ù¥}½Õ¹ÐôôÁTñðÙ¥}½Õ¹Ðø-}	I%}5a}Y%L¤(ÉÑÕÉ¸-}	I%}%9Y1%}IU59Pì((Õ¥¹ÐØÑ}Ð½µµ½¸ôU%9PØÑ}5`ì(½È¡Í¥é}Ð¤ôÁTì¤ðÙ¥}½Õ¹Ðì¬­¤¤½µµ½¸ôÙ¥}Á¥±¥Ñ¥Ím¥tì(©½µµ½¹}Á¥±¥Ñ¥Ìô½µµ½¸ì(ÉÑÕÉ¸-}	I%}=,ì)ô()­É¥MÑÑÕÌ­}É¥}ÅÕ±}ÍåÍÑµ}Í¡É (Õ¥¹ÐØÑ}ÐÑ½Ñ±}Õ¹¥ÑÌ°(½¹ÍÐÕ¥¹ÐÌÉ}Ð©Ý¥¡ÑÌ°(Í¥é}ÐÁÉÑ¥¥Á¹Ñ}½Õ¹Ð°(Õ¥¹ÐØÑ}Ð©É¹ÑÌ(¤ì(¥¡Ý¥¡ÑÌôô9U10ñðÉ¹ÑÌôô9U10ñðÁÉÑ¥¥Á¹Ñ}½Õ¹ÐôôÁTñð(ÁÉÑ¥¥Á¹Ñ}½Õ¹Ðø-}	I%}5a}AIQ%%A9QL¤(ÉÑÕÉ¸-}	I%}%9Y1%}IU59Pì((ÿÿÿuint64_t weight_sum = 0U;
    for (size_t i = 0U; i < participant_count; ++i) {
        if (weights[i] == 0U || !add_u64(weight_sum, weights[i], &weight_sum) ||
            weight_sum > UINT64_C(1000000))
            return DAK_FABRIC_INVALID_ARGUMENT;
    }

    const uint64_t quotient = total_units / weight_sum;
    const uint64_t remainder = total_units % weight_sum;
    uint64_t allocated = 0U;
    for (size_t i = 0U; i < participant_count; ++i) {
        uint64_t weighted_base = 0U;
        uint64_t weighted_remainder = 0U;
        if (!multiply_u64(quotient, weights[i], &weighted_base) ||
            !multiply_u64(remainder, weights[i], &weighted_remainder))
            return DAK_FABRIC_OVERFLOW;
        const uint64_t share = weighted_base + weighted_remainder / weight_sum;
        if (!add_u64(allocated, share, &allocated)) return DAK_FABRIC_OVERFLOW;
        grants[i] = share;
    }

    uint64_t remaining = total_units - allocated;
    for (size_t i = 0U; remaining != 0U && i < participant_count; ++i) {
        ++grants[i];
        --remaining;
    }
    return remaining == 0U ? DAK_FABRIC_OK : DAK_FABRIC_INVALID_STATE;
}

void dak_fabric_debug_log_init(DakFabricDebugLog *log) {
    if (log == NULL) return;
    (void)memset(log, 0, sizeof(*log));
    log->next_sequence = UINT64_C(1);
}

DakFabricStatus ÿÿÿ­}É¥}Õ}±½}ÁÕÍ  (­É¥Õ1½©±½°(½¹ÍÐ­É¥ÕÙ¹Ð©Ù¹Ð(¤ì(¥¡±½ôô9U10ñðÙ¹Ðôô9U10ñðÙ¹Ð´ùÑ¥µÍÑµÁ}¹ÌôôÁTñð(Ù¹Ð´ùÁÕ}¥øô-}	I%}5a}AIQ%%A9QLñðÙ¹Ð´ùÍÙÉ¥ÑäøÝT¤(ÉÑÕÉ¸-}	I%}%9Y1%}IU59Pì(¥¡±½´ù¹áÑ}ÍÅÕ¹ôôU%9PØÑ}5`¤ÉÑÕÉ¸-}	I%}=YI1=\ì((­É¥ÕÙ¹ÐÍÑ½Éô©Ù¹Ðì(ÍÑ½É¹ÍÅÕ¹ô±½´ù¹áÑ}ÍÅÕ¹ì(±½´ùÙ¹ÑÍm±½´ù¹áÑ}¥¹átôÍÑ½Éì(±½´ù¹áÑ}¥¹àô¡±½´ù¹áÑ}¥¹à¬ÅT¤-}	Iÿÿÿ