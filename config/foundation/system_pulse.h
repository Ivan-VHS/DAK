#ifndef DAK_SYSTEM_PULSE_H
#define DAK_SYSTEM_PULSE_H

#include "layer_matrix.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_PULSE_ABI_VERSION 1u
#define DAK_SYSTEM_PULSE_MAX_SERVICES 64u
#define DAK_SYSTEM_PULSE_MAX_LAYERS 64u

typedef enum dak_system_service_state {
    DAK_SYSTEM_SERVICE_STARTING = 1,
    DAK_SYSTEM_SERVICE_RUNNING = 2,
    DAK_SYSTEM_SERVICE_STOPPING = 3,
    DAK_SYSTEM_SERVICE_STOPPED = 4,
    DAK_SYSTEM_SERVICE_FAILED = 5
} dak_system_service_state;

typedef enum dak_system_pulse_health {
    DAK_SYSTEM_PULSE_HEALTHY = 0,
    DAK_SYSTEM_PULSE_DEGRADED = 1,
    DAK_SYSTEM_PULSE_BLOCKED = 2
} dak_system_pulse_health;

typedef enum dak_system_pulse_status {
    DAK_SYSTEM_PULSE_OK = 0,
    DAK_SYSTEM_PULSE_INVALID_ARGUMENT = -1,
    DAK_SYSTEM_PULSE_UNSUPPORTED_VERSION = -2,
    DAK_SYSTEM_PULSE_CAPACITY_EXCEEDED = -3,
    DAK_SYSTEM_PULSE_INVALID_SERVICE = -4,
    DAK_SYSTEM_PULSE_DUPLICATE_SERVICE = -5,
    DAK_SYSTEM_PULSE_INVALID_LAYER = -6,
    DAK_SYSTEM_PULSE_DUPLICATE_LAYER = -7,
    DAK_SYSTEM_PULSE_FUTURE_TIMESTAMP = -8,
    DAK_SYSTEM_PULSE_INCONSISTENT_ASSESSMENT = -9
} dak_system_pulse_status;

enum {
    DAK_SYSTEM_PULSE_SERVICE_REQUIRED = UINT32_C(1) << 0,
    DAK_SYSTEM_PULSE_LAYER_REQUIRED = UINT32_C(1) << 0
};

typedef struct dak_system_service_observation_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t service_id;
    uint32_t generation;
    dak_system_service_state state;
    uint32_t flags;
    uint64_t observed_at_tick;
    uint64_t last_transition_tick;
    uint32_t reserved;
} dak_system_service_observation_v1;

typedef struct dak_system_layer_observation_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t flags;
    uint32_t reserved;
    dak_layer_assessment_v1 assessment;
} dak_system_layer_observation_v1;

typedef struct dak_system_pulse_input_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint64_t now_tick;
    uint64_t stale_after_ticks;
    const dak_system_service_observation_v1 *services;
    size_t service_count;
    const dak_system_layer_observation_v1 *layers;
    size_t layer_count;
    uint32_t reserved;
} dak_system_pulse_input_v1;

typedef struct dak_system_pulse_snapshot_v1 {
    uint32_t struct_size;
    uint32_t version;
    dak_system_pulse_health health;
    uint32_t service_count;
    uint32_t healthy_services;
    uint32_t degraded_services;
    uint32_t blocked_services;
    uint32_t stale_services;
    uint32_t unavailable_services;
    uint32_t transitioning_services;
    uint32_t layer_count;
    uint32_t integrated_layers;
    uint32_t target_tested_layers;
    uint32_t hardware_qualified_layers;
    uint32_t required_layers_blocked;
    uint32_t target_unverified_layers;
    uint32_t hardware_unqualified_layers;
    uint64_t generated_at_tick;
    uint32_t reserved[4];
} dak_system_pulse_snapshot_v1;

/*
 * Build a deterministic, read-only snapshot from caller-owned observations.
 * A stale_after_ticks value of zero disables age-based staleness checks.
 * On any error, out_snapshot is left unchanged.
 */
dak_system_pulse_status dak_system_pulse_build(
    const dak_system_pulse_input_v1 *input,
    dak_system_pulse_snapshot_v1 *out_snapshot
);

const char *dak_system_pulse_status_name(dak_system_pulse_status status);
const char *dak_system_pulse_health_name(dak_system_pulse_health health);

#ifdef __cplusplus
}
#endif

#endif
