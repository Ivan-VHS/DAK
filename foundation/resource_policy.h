#ifndef DAK_RESOURCE_POLICY_H
#define DAK_RESOURCE_POLICY_H

#include <stdint.h>

#if defined(_WIN32)
#  if defined(DAK_RESOURCE_POLICY_BUILD)
#    define DAK_RESOURCE_POLICY_API __declspec(dllexport)
#  else
#    define DAK_RESOURCE_POLICY_API __declspec(dllimport)
#  endif
#else
#  define DAK_RESOURCE_POLICY_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_ro_memory_pressure {
    DAK_RO_MEMORY_NORMAL = 0,
    DAK_RO_MEMORY_WARNING = 1,
    DAK_RO_MEMORY_CRITICAL = 2
} dak_ro_memory_pressure;

DAK_RESOURCE_POLICY_API int dak_ro_memory_pressure_next(
    uint16_t utilization_permille, uint8_t current_state,
    uint16_t warning_enter_permille, uint16_t critical_enter_permille,
    uint16_t warning_exit_permille, uint16_t critical_exit_permille,
    uint8_t *next_state);

DAK_RESOURCE_POLICY_API uint32_t dak_ro_worker_load_permille(
    uint32_t active_tasks, uint32_t task_capacity,
    uint16_t memory_pressure_permille);

#ifdef __cplusplus
}
#endif
#endif
