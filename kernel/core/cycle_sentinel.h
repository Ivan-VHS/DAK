#ifndef DAK_KERNEL_CYCLE_SENTINEL_H
#define DAK_KERNEL_CYCLE_SENTINEL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CYCLE_SENTINEL_VERSION 1u
#define DAK_CYCLE_SENTINEL_HISTORY_CAPACITY 64u
#define DAK_CYCLE_SENTINEL_MAX_IMPACT 1000u
#define DAK_CYCLE_SENTINEL_REVIEW_THRESHOLD UINT64_C(2000)
#define DAK_CYCLE_SENTINEL_CONTAINMENT_THRESHOLD UINT64_C(5000)

typedef enum dak_cycle_event_code {
    DAK_CYCLE_EVENT_BOOT = 1u,
    DAK_CYCLE_EVENT_OBSERVATION = 2u,
    DAK_CYCLE_EVENT_ACCESS_DENIED = 3u,
    DAK_CYCLE_EVENT_REPLAY_DETECTED = 4u,
    DAK_CYCLE_EVENT_INTEGRITY_FAILURE = 5u,
    DAK_CYCLE_EVENT_RESOURCE_PRESSURE = 6u,
    DAK_CYCLE_EVENT_RECOVERY_VERIFIED = 7u
} dak_cycle_event_code;

typedef enum dak_cycle_status {
    DAK_CYCLE_STATUS_OK = 0,
    DAK_CYCLE_STATUS_INVALID_ARGUMENT = -1,
    DAK_CYCLE_STATUS_NOT_INITIALIZED = -2,
    DAK_CYCLE_STATUS_INVALID_EVENT = -3,
    DAK_CYCLE_STATUS_TIME_REVERSED = -4,
    DAK_CYCLE_STATUS_SEQUENCE_EXHAUSTED = -5,
    DAK_CYCLE_STATUS_CORRUPT_STATE = -6
} dak_cycle_status;

typedef enum dak_cycle_risk_state {
    DAK_CYCLE_RISK_WATCHING = 0u,
    DAK_CYCLE_RISK_REVIEW_REQUIRED = 1u,
    DAK_CYCLE_RISK_CONTAINMENT_RECOMMENDED = 2u
} dak_cycle_risk_state;

typedef enum dak_cycle_recommendation {
    DAK_CYCLE_RECOMMEND_NONE = 0u,
    DAK_CYCLE_RECOMMEND_REVIEW = 1u,
    DAK_CYCLE_RECOMMEND_CONTAINMENT = 2u
} dak_cycle_recommendation;

typedef struct dak_cycle_event {
    uint64_t sequence;
    uint64_t logical_tick;
    uint64_t subject_id;
    uint32_t code;
    uint32_t impact;
} dak_cycle_event;

typedef struct dak_cycle_sentinel {
    uint64_t generation;
    uint64_t next_sequence;
    uint64_t last_logical_tick;
    uint32_t count;
    uint32_t next_slot;
    uint32_t initialized;
    uint32_t reserved;
    dak_cycle_event history[DAK_CYCLE_SENTINEL_HISTORY_CAPACITY];
} dak_cycle_sentinel;

typedef struct dak_cycle_assessment {
    uint64_t generation;
    uint64_t risk_score;
    uint32_t event_count;
    uint32_t state;
    uint32_t recommendation;
    uint32_t reserved;
} dak_cycle_assessment;

/* Early-boot use is single-writer. SMP callers must serialize record operations. */
dak_cycle_status dak_cycle_sentinel_init(dak_cycle_sentinel *sentinel);
dak_cycle_status dak_cycle_sentinel_record(
    dak_cycle_sentinel *sentinel,
    uint64_t logical_tick,
    uint64_t subject_id,
    uint32_t event_code,
    uint32_t impact
);
dak_cycle_status dak_cycle_sentinel_assess(
    const dak_cycle_sentinel *sentinel,
    dak_cycle_assessment *assessment
);
dak_cycle_status dak_cycle_sentinel_event_at(
    const dak_cycle_sentinel *sentinel,
    uint32_t oldest_first_index,
    dak_cycle_event *event
);
int dak_cycle_sentinel_state_valid(const dak_cycle_sentinel *sentinel);

#ifdef __cplusplus
}
#endif

#endif
