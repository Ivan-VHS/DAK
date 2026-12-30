#ifndef PYTYLIKI_OBSERVATION_FRAME_H
#define PYTYLIKI_OBSERVATION_FRAME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_OBSERVATION_FRAME_V1 1u
#define PL_OBSERVATION_MAX_CHANNELS 128u
#define PL_OBSERVATION_MAX_FRAME_BYTES (1024u * 1024u)
#define PL_OBSERVATION_MAX_DEADLINE_MS 60000u

typedef enum {
    PL_OBS_CLOCK_UTC = 1,
    PL_OBS_CLOCK_MONOTONIC = 2,
    PL_OBS_CLOCK_DEVICE = 3,
    PL_OBS_CLOCK_EXTERNAL = 4
} pl_observation_clock_domain;

typedef enum {
    PL_OBS_SYNC_SYNCHRONIZED = 1,
    PL_OBS_SYNC_ESTIMATED = 2,
    PL_OBS_SYNC_UNSYNCHRONIZED = 3,
    PL_OBS_SYNC_UNKNOWN = 4
} pl_observation_sync_state;

typedef enum {
    PL_OBS_SOURCE_READ_ONLY = 1
} pl_observation_source_mode;

typedef enum {
    PL_OBS_VALUE_VALID = 1,
    PL_OBS_VALUE_SUSPECT = 2,
    PL_OBS_VALUE_INVALID = 3,
    PL_OBS_VALUE_UNAVAILABLE = 4
} pl_observation_quality;

typedef enum {
    PL_OBS_UNCERTAINTY_STANDARD = 1,
    PL_OBS_UNCERTAINTY_EXPANDED = 2,
    PL_OBS_UNCERTAINTY_INTERVAL = 3,
    PL_OBS_UNCERTAINTY_UNKNOWN = 4
} pl_observation_uncertainty_kind;

typedef struct {
    char channel_id[64];
    char quantity_id[64];
    char unit_ucum[32];
    double value;
    uint8_t has_value;
    pl_observation_quality quality;
    pl_observation_uncertainty_kind uncertainty_kind;
    double uncertainty;
    double lower_bound;
    double upper_bound;
} pl_observation_measurement;

typedef struct {
    pl_observation_clock_domain domain;
    pl_observation_sync_state sync_state;
    uint64_t observed_at_ns;
    uint64_t uncertainty_ns;
    uint8_t has_estimated_drift;
    double estimated_drift_ppm;
} pl_observation_clock;

typedef struct {
    uint32_t schema_version;
    char frame_id[64];
    char captured_at_utc[32];
    char adapter_id[64];
    char device_id[64];
    pl_observation_source_mode source_mode;
    pl_observation_clock clock;
    pl_observation_measurement measurements[PL_OBSERVATION_MAX_CHANNELS];
    size_t measurement_count;
    uint32_t payload_bytes;
    uint32_t deadline_ms;
    char payload_sha256[65];
} pl_observation_frame;

/* Pure validation only. This API never opens devices, writes hardware,
 * allocates memory, starts threads, performs I/O or changes measurement values. */
typedef enum {
    PL_OBSERVATION_OK = 0,
    PL_OBSERVATION_INVALID = 1,
    PL_OBSERVATION_LIMIT = 2,
    PL_OBSERVATION_CONFLICT = 3
} pl_observation_status;

pl_observation_status pl_observation_frame_v1_validate(
    const pl_observation_frame *frame);
const char *pl_observation_status_name(pl_observation_status status);

#ifdef __cplusplus
}
#endif

#endif
