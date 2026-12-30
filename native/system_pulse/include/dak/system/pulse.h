#ifndef DAK_SYSTEM_PULSE_H
#define DAK_SYSTEM_PULSE_H

#include <stddef.h>
#include <stdint.h>

#include "layer_matrix.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_PULSE_ABI_VERSION 1u
#define DAK_SYSTEM_PULSE_MAX_SERVICES 64u
#define DAK_SYSTEM_PULSE_MAX_LAYERS 64u
#define DAK_SYSTEM_PULSE_JSON_MAX_SIZE 512u

typedef enum dak_system_pulse_status {
    DAK_SYSTEM_PULSE_OK = 0,
    DAK_SYSTEM_PULSE_INVALID_ARGUMENT = -1,
    DAK_SYSTEM_PULSE_INVALID_VERSION = -2,
    DAK_SYSTEM_PULSE_LIMIT_EXCEEDED = -3,
    DAK_SYSTEM_PULSE_INVALID_SERVICE = -4,
    DAK_SYSTEM_PULSE_DUPLICATE_SERVICE = -5,
    DAK_SYSTEM_PULSE_INVALID_LAYER = -6,
    DAK_SYSTEM_PULSE_DUPLICATE_LAYER = -7,
    DAK_SYSTEM_PULSE_INVALID_SNAPSHOT = -8,
    DAK_SYSTEM_PULSE_BUFFER_TOO_SMALL = -9
} dak_system_pulse_status;

typedef enum dak_system_pulse_health {
    DAK_SYSTEM_PULSE_HEALTHY = 0,
    DAK_SYSTEM_PULSE_DEGRADED = 1,
    DAK_SYSTEM_PULSE_BLOCKED = 2
} dak_system_pulse_health;

typedef enum dak_system_pulse_service_state {
    DAK_SYSTEM_PULSE_SERVICE_ONLINE = 1,
    DAK_SYSTEM_PULSE_SERVICE_STARTING = 2,
    DAK_SYSTEM_PULSE_SERVICE_RESTARTING = 3,
    DAK_SYSTEM_PULSE_SERVICE_STOPPED = 4,
    DAK_SYSTEM_PULSE_SERVICE_FAILED = 5,
    DAK_SYSTEM_PULSE_SERVICE_QUARANTINED = 6
} dak_system_pulse_service_state;

enum {
    DAK_SYSTEM_PULSE_SERVICE_REQUIRED = UINT32_C(1) << 0
};

#define DAK_SYSTEM_PULSE_SERVICE_KNOWN_FLAGS \
    DAK_SYSTEM_PULSE_SERVICE_REQUIRED

enum {
    DAK_SYSTEM_PULSE_FLAG_NO_SERVICE_DATA = UINT32_C(1) << 0,
    DAK_SYSTEM_PULSE_FLAG_REQUIRED_SERVICE_UNAVAILABLE = UINT32_C(1) << 1,
    DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE = UINT32_C(1) << 2,
    DAK_SYSTEM_PULSE_FLAG_STALE_SERVICE = UINT32_C(1) << 3,
    DAK_SYSTEM_PULSE_FLAG_REQUIRED_LAYER_UNINTEGRATED = UINT32_C(1) << 4,
    DAK_SYSTEM_PULSE_FLAG_LAYER_NOT_TARGET_TESTED = UINT32_C(1) << 5,
    DAK_SYSTEM_PULSE_FLAG_HARDWARE_NOT_QUALIFIED = UINT32_C(1) << 6,
    DAK_SYSTEM_PULSE_FLAG_NO_LAYER_DATA = UINT32_C(1) << 7
};

#define DAK_SYSTEM_PULSE_KNOWN_FLAGS ( \
    DAK_SYSTEM_PULSE_FLAG_NO_SERVICE_DATA | \
    DAK_SYSTEM_PULSE_FLAG_REQUIRED_SERVICE_UNAVAILABLE | \
    DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE | \
    DAK_SYSTEM_PULSE_FLAG_STALE_SERVICE | \
    DAK_SYSTEM_PULSE_FLAG_REQUIRED_LAYER_UNINTEGRATED | \
    DAK_SYSTEM_PULSE_FLAG_LAYER_NOT_TARGET_TESTED | \
    DAK_SYSTEM_PULSE_FLAG_HARDWARE_NOT_QUALIFIED | \
    DAK_SYSTEM_PULSE_FLAG_NO_LAYER_DATA)

typedef struct dak_system_pulse_service_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t service_id;
    uint32_t generation;
    uint32_t state;
    uint32_t flags;
    uint64_t last_transition_ticks;
} dak_system_pulse_service_v1;

typedef struct dak_system_pulse_layer_v1 {
    uint32_t struct_size;
    uint32_t version;
    dak_layer_assessment_v1 assessment;
    uint32_t flags;
} dak_system_pulse_layer_v1;

enum {
    DAK_SYSTEM_PULSE_LAYER_REQUIRED = UINT32_C(1) << 0
};

#define DAK_SYSTEM_PULSE_LAYER_KNOWN_FLAGS \
    DAK_SYSTEM_PULSE_LAYER_REQUIRED

typedef struct dak_system_pulse_input_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint64_t observed_ticks;
    uint64_t stale_after_ticks;
    const dak_system_pulse_service_v1 *services;
    size_t service_count;
    const dak_system_pulse_layer_v1 *layers;
    size_t layer_count;
} dak_system_pulse_input_v1;

typedef struct dak_system_pulse_snapshot_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t health;
    uint32_t flags;
    uint64_t observed_ticks;
    uint32_t services_seen;
    uint32_t services_online;
    uint32_t services_transitioning;
    uint32_t services_stopped;
    uint32_t services_failed;
    uint32_t services_quarantined;
    uint32_t services_stale;
    uint32_t required_services_unavailable;
    uint32_t layers_seen;
    uint32_t layers_integrated;
    uint32_t layers_target_tested;
    uint32_t layers_hardware_qualified;
    uint32_t required_layers_unintegrated;
} dak_system_pulse_snapshot_v1;

/*
 * Build a deterministic, read-only system snapshot from trusted observations.
 * All input storage remains caller-owned. No allocation, I/O, locks, syscalls,
 * service control or hardware access occurs here.
 *
 * The output is unchanged when validation fails. A successful snapshot is a
 * summary of supplied evidence, not proof of a booted kernel or live hardware.
 */
dak_system_pulse_status dak_system_pulse_build(
    const dak_system_pulse_input_v1 *input,
    dak_system_pulse_snapshot_v1 *snapshot
);

/*
 * Serialize a validated snapshot using the dak.system-pulse.snapshot.v1 JSON
 * shape. The function allocates no memory and performs no I/O.
 *
 * A NULL output with zero capacity is a size query. required_size includes the
 * trailing NUL. If the buffer is too small, neither it nor the snapshot is
 * modified. observed_ticks is emitted as a decimal string to preserve uint64
 * precision in JavaScript and other IEEE-754 based consumers.
 */
dak_system_pulse_status dak_system_pulse_format_json_v1(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *output,
    size_t output_capacity,
    size_t *required_size
);

const char *dak_system_pulse_health_name(uint32_t health);
const char *dak_system_pulse_status_name(dak_system_pulse_status status);

#ifdef __cplusplus
}
#endif

#endif
