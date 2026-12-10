#include "resource_policy.h"

#include <limits.h>
#include <stddef.h>

static int thresholds_valid(uint16_t warning_enter, uint16_t critical_enter,
    uint16_t warning_exit, uint16_t critical_exit)
{
    return warning_exit < warning_enter && warning_enter < critical_exit &&
        critical_exit < critical_enter && critical_enter <= 1000U;
}

int dak_ro_memory_pressure_next(uint16_t utilization_permille, uint8_t current_state,
    uint16_t warning_enter_permille, uint16_t critical_enter_permille,
    uint16_t warning_exit_permille, uint16_t critical_exit_permille, uint8_t *next_state)
{
    uint8_t next;
    if (next_state == NULL || utilization_permille > 1000U ||
        current_state > (uint8_t)DAK_RO_MEMORY_CRITICAL ||
        !thresholds_valid(warning_enter_permille, critical_enter_permille,
            warning_exit_permille, critical_exit_permille)) return -1;

    next = current_state;
    switch ((dak_ro_memory_pressure)current_state) {
    case DAK_RO_MEMORY_NORMAL:
        if (utilization_permille >= critical_enter_permille) next = DAK_RO_MEMORY_CRITICAL;
        else if (utilization_permille >= warning_enter_permille) next = DAK_RO_MEMORY_WARNING;
        break;
    case DAK_RO_MEMORY_WARNING:
        if (utilization_permille >= critical_enter_permille) next = DAK_RO_MEMORY_CRITICAL;
        else if (utilization_permille <= warning_exit_permille) next = DAK_RO_MEMORY_NORMAL;
        break;
    case DAK_RO_MEMORY_CRITICAL:
        if (utilization_permille <= warning_exit_permille) next = DAK_RO_MEMORY_NORMAL;
        else if (utilization_permille <= critical_exit_permille) next = DAK_RO_MEMORY_WARNING;
        break;
    default: return -1;
    }
    *next_state = next;
    return 0;
}

uint32_t dak_ro_worker_load_permille(uint32_t active_tasks, uint32_t task_capacity,
    uint16_t memory_pressure_permille)
{
    uint64_t occupancy, weighted;
    if (task_capacity == 0U || memory_pressure_permille > 1000U) return UINT32_MAX;
    occupancy = active_tasks >= task_capacity ? 1000U :
        ((uint64_t)active_tasks * 1000U) / task_capacity;
    weighted = (occupancy * 75U + (uint64_t)memory_pressure_permille * 25U) / 100U;
    return weighted > 1000U ? 1000U : (uint32_t)weighted;
}
