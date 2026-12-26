#ifndef DAK_SYSTEM_PULSE_H
#define DAK_SYSTEM_PULSE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_PULSE_ABI_VERSION 1u
#define DAK_SYSTEM_PULSE_COMPONENT_CAPACITY 32u
#define DAK_SYSTEM_PULSE_NAME_CAPACITY 32u

typedef enum dak_system_pulse_state {
    DAK_SYSTEM_PULSE_STATE_UNKNOWN = 0,
    DAK_SYSTEM_PULSE_STATE_STARTING = 1,
    DAK_SYSTEM_PULSE_STATE_HEALTHY = 2,
    DAK_SYSTEM_PULSE_STATE_DEGRADED = 3,
    DAK_SYSTEM_PULSE_STATE_FAILED = 4,
    DAK_SYSTEM_PULSE_STATE_UNAVAILABLE = 5
} dak_system_pulse_state;

typedef enum dak_system_pulse_health {
    DAK_SYSTEM_PULSE_HEALTH_UNKNOWN = 0,
    DAK_SYSTEM_PULSE_HEALTHY = 1,
    DAK_SYSTEM_PULSE_HEALTH_DEGRADED = 2,
    DAK_SYSTEM_PULSE_HEALTH_FAILED = 3
} dak_system_pulse_health;

typedef enum dak_system_pulse_result {
    DAK_SYSTEM_PULSE_OK = 0,
    DAK_SYSTEM_PULSE_INVALID_ARGUMENT = -1,
    DAK_SYSTEM_PULSE_BAD_ABI = -2,
    DAK_SYSTEM_PULSE_BAD_SAMPLE = -3,
    DAK_SYSTEM_PULSE_FULL = -4,
    DAK_SYSTEM_PULSE_STALE_GENERATION = -5,
    DAK_SYSTEM_PULSE_OUT_OF_ORDER = -6,
    DAK_SYSTEM_PULSE_CLOCK_REGRESSION = -7
} dak_system_pulse_result;

/*
 * A producer publishes one complete, bounded observation. Timestamps must
 * come from the same monotonic clock used by snapshot(). Generation increases
 * whenever a component is restarted or replaced.
 */
typedef struct dak_system_pulse_sample_v1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t component_id;
    uint32_t generation;
    uint64_t observed_at_ms;
    dak_system_pulse_state state;
    char name[DAK_SYSTEM_PULSE_NAME_CAPACITY];
} dak_system_pulse_sample_v1;

/*
 * Fixed-capacity registry: no heap, hidden allocation, file I/O or syscalls.
 * The owner must externally serialize publish(), find() and snapshot().
 */
typedef struct dak_system_pulse_registry_v1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint64_t freshness_window_ms;
    uint32_t count;
    dak_system_pulse_sample_v1 samples[DAK_SYSTEM_PULSE_COMPONENT_CAPACITY];
} dak_system_pulse_registry_v1;

typedef struct dak_system_pulse_summary_v1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint64_t observed_at_ms;
    uint64_t oldest_sample_at_ms;
    uint64_t newest_sample_at_ms;
    uint32_t component_count;
    uint32_t unknown_count;
    uint32_t starting_count;
    uint32_t healthy_count;
    uint32_t degraded_count;
    uint32_t failed_count;
    uint32_t unavailable_count;
    uint32_t stale_count;
    dak_system_pulse_health health;
} dak_system_pulse_summary_v1;

/* Initialize an empty registry. A zero freshness window is rejected. */
dak_system_pulse_result dak_system_pulse_init(
    dak_system_pulse_registry_v1 *registry,
    uint64_t freshness_window_ms
);

/* Insert or atomically replace the latest sample for a component ID. */
dak_system_pulse_result dak_system_pulse_publish(
    dak_system_pulse_registry_v1 *registry,
    const dak_system_pulse_sample_v1 *sample
);

/* Return a read-only pointer to a component's latest sample, or NULL. */
const dak_system_pulse_sample_v1 *dak_system_pulse_find(
    const dak_system_pulse_registry_v1 *registry,
    uint32_t component_id
);

/* Aggregate current health without consulting a clock or hardware itself. */
dak_system_pulse_result dak_system_pulse_snapshot(
    const dak_system_pulse_registry_v1 *registry,
    uint64_t now_ms,
    dak_system_pulse_summary_v1 *summary
);

const char *dak_system_pulse_state_name(dak_system_pulse_state state);
const char *dak_system_pulse_health_name(dak_system_pulse_health health);
const char *dak_system_pulse_result_name(dak_system_pulse_result result);

#ifdef __cplusplus
}
#endif

#endif
