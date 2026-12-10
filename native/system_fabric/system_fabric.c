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

DakFabricStatus ÿÿÿ­}É¥}ÍÑ¥µÑ}½ÁÁÉ}½½±¥¹ (¥¹ÐÌÉ}Ðµ¥¹Ñ}µ¥±±¥±Í¥ÕÌ°(¥¹ÐÌÉ}ÐÑµÁÉÑÕÉ}±¥µ¥Ñ}µ¥±±¥±Í¥ÕÌ°(Õ¥¹ÐÌÉ}ÐÁ­}Á½ÝÉ}µ¥±±¥ÝÑÑÌ°(Õ¥¹ÐÌÉ}Ð½ÁÁÉ}Ñ¡Éµ±}ÉÍ¥ÍÑ¹}µ¥±±¥±Í¥ÕÍ}ÁÉ}ÝÑÐ°(­É¥½ÁÁÉQ¡Éµ±ÍÑ¥µÑ©ÍÑ¥µÑ(¤ì(¥¡ÍÑ¥µÑôô9U10ñðÑµÁÉÑÕÉ}±¥µ¥Ñ}µ¥±±¥±Í¥ÕÌðôµ¥¹Ñ}µ¥±±¥±Í¥ÕÌñð(½ÁÁÉ}Ñ¡Éµ±}ÉÍ¥ÍÑ¹}µ¥±±¥±Í¥ÕÍ}ÁÉ}ÝÑÐôôÁTñð(½ÁÁÉ}Ñ¡Éµ±}ÉÍ¥ÍÑ¹}µ¥±±¥±Í¥ÕÍ}ÁÉ}Ýÿÿÿ