#ifndef DAK_AETHER_PULSE_H
#define DAK_AETHER_PULSE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_AETHER_PULSE_ABI 1U
#define DAK_AETHER_PULSE_DEFAULT_INTERVAL_MS 5000U
#define DAK_AETHER_PULSE_MIN_INTERVAL_MS 1000U
#define DAK_AETHER_PULSE_MAX_INTERVAL_MS 60000U
#define DAK_AETHER_PULSE_RETENTION_MS UINT64_C(300000)
#define DAK_AETHER_PULSE_HISTORY_CAPACITY 300U

#define DAK_AETHER_PULSE_METRIC_CPU UINT32_C(0x01)
#define DAK_AETHER_PULSE_METRIC_MEMORY UINT32_C(0x02)
#define DAK_AETHER_PULSE_METRIC_THERMAL UINT32_C(0x04)
#define DAK_AETHER_PULSE_METRIC_IO UINT32_C(0x08)
#define DAK_AETHER_PULSE_METRIC_ALL (DAK_AETHER_PULSE_METRIC_CPU | \
    DAK_AETHER_PULSE_METRIC_MEMORY | DAK_AETHER_PULSE_METRIC_THERMAL | \
    DAK_AETHER_PULSE_METRIC_IO)

typedef enum dak_aether_pulse_status {
    DAK_AETHER_PULSE_OK = 0,
    DAK_AETHER_PULSE_INVALID_ARGUMENT,
    DAK_AETHER_PULSE_INVALID_STATE,
    DAK_AETHER_PULSE_CONSENT_REQUIRED,
    DAK_AETHER_PULSE_ALREADY_RUNNING,
    DAK_AETHER_PULSE_NOT_RUNNING,
    DAK_AETHER_PULSE_INVALID_SAMPLE,
    DAK_AETHER_PULSE_SEQUENCE_NOT_MONOTONIC,
    DAK_AETHER_PULSE_TIME_NOT_MONOTONIC,
    DAK_AETHER_PULSE_SAMPLE_TOO_SOON,
    DAK_AETHER_PULSE_NOT_FOUND,
    DAK_AETHER_PULSE_OVERFLOW
} dak_aether_pulse_status;

/* Device-local aggregate metrics only. No identity, process or app context. */
typedef struct dak_aether_pulse_sample_v1 {
    uint64_t session_generation;
    uint64_t sequence;
    uint64_t monotonic_ms;
    uint32_t valid_mask;
    uint16_t cpu_pressure_permille;
    uint16_t memory_pressure_permille;
    uint16_t thermal_pressure_permille;
    uint16_t io_pressure_permille;
} dak_aether_pulse_sample_v1;

typedef struct dak_aether_pulse_state_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t sample_interval_ms;
    uint32_t retained_samples;
    uint64_t generation;
    uint64_t last_sequence;
    uint64_t last_sample_monotonic_ms;
    uint8_t collecting;
    uint8_t user_opt_in;
    uint8_t reserved[6];
} dak_aether_pulse_state_v1;

typedef struct dak_aether_pulse {
    dak_aether_pulse_sample_v1 history[DAK_AETHER_PULSE_HISTORY_CAPACITY];
    uint32_t head;
    uint32_t count;
    uint32_t sample_interval_ms;
    uint64_t generation;
    uint64_t last_sequence;
    uint64_t last_sample_monotonic_ms;
    uint64_t last_observed_monotonic_ms;
    uint8_t initialized;
    uint8_t collecting;
    uint8_t user_opt_in;
    uint8_t has_sample;
    uint8_t has_observed_time;
} dak_aether_pulse;

/* Caller serializes all operations; this bounded core contains no worker or lock. */
/* interval_ms == 0 selects the documented 5-second default. */
dak_aether_pulse_status dak_aether_pulse_init(
    dak_aether_pulse *pulse,
    uint32_t interval_ms
);

/* The caller may pass 1 only after a visible, explicit user opt-in action. */
dak_aether_pulse_status dak_aether_pulse_start(
    dak_aether_pulse *pulse,
    uint8_t explicit_user_opt_in
);

/* Revocation stops collection, invalidates old callbacks and clears memory. */
dak_aether_pulse_status dak_aether_pulse_stop(dak_aether_pulse *pulse);

/* Accepts only normalized aggregate metrics from an approved read-only adapter. */
dak_aether_pulse_status dak_aether_pulse_publish(
    dak_aether_pulse *pulse,
    const dak_aether_pulse_sample_v1 *sample
);

/* Expire old samples even when a provider has temporarily stopped responding. */
dak_aether_pulse_status dak_aether_pulse_expire(
    dak_aether_pulse *pulse,
    uint64_t now_monotonic_ms
);

dak_aether_pulse_status dak_aether_pulse_latest(
    const dak_aether_pulse *pulse,
    dak_aether_pulse_sample_v1 *out_sample
);

dak_aether_pulse_status dak_aether_pulse_history_at(
    const dak_aether_pulse *pulse,
    uint32_t oldest_offset,
    dak_aether_pulse_sample_v1 *out_sample
);

dak_aether_pulse_status dak_aether_pulse_get_state(
    const dak_aether_pulse *pulse,
    dak_aether_pulse_state_v1 *out_state
);

const char *dak_aether_pulse_status_name(dak_aether_pulse_status status);

#ifdef __cplusplus
}
#endif

#endif /* DAK_AETHER_PULSE_H */
