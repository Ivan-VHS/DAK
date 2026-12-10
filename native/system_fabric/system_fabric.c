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
        (int64_t)