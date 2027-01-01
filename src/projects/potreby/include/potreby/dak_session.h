#ifndef POTREBY_DAK_SESSION_H
#define POTREBY_DAK_SESSION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_DAK_SESSION_ABI_MAJOR 1u
#define POTREBY_DAK_SESSION_ABI_MINOR 0u
#define POTREBY_DAK_SESSION_MAX_INPUT_EVENTS 128u
#define POTREBY_DAK_SESSION_MAX_RENDER_COMMANDS 65536u
#define POTREBY_DAK_SESSION_MAX_WIDTH 8192u
#define POTREBY_DAK_SESSION_MAX_HEIGHT 8192u
#define POTREBY_DAK_SESSION_MAX_MEMORY_BYTES UINT64_C(1073741824)
#define POTREBY_DAK_SESSION_MAX_SURFACE_BYTES UINT64_C(134217728)
#define POTREBY_DAK_SESSION_MAX_WORKERS 16u
#define POTREBY_DAK_SESSION_ARGB8888 1u

typedef enum PotrebyDakSessionState {
    POTREBY_DAK_SESSION_ACTIVE = 1u,
    POTREBY_DAK_SESSION_BACKGROUND = 2u,
    POTREBY_DAK_SESSION_SUSPENDED = 3u,
    POTREBY_DAK_SESSION_STOPPING = 4u,
    POTREBY_DAK_SESSION_REVOKED = 5u
} PotrebyDakSessionState;

typedef enum PotrebyDakSessionCapability {
    POTREBY_DAK_CAP_CLOCK_READ = UINT64_C(1) << 0,
    POTREBY_DAK_CAP_INPUT_READ = UINT64_C(1) << 1,
    POTREBY_DAK_CAP_SURFACE_PRESENT = UINT64_C(1) << 2,
    POTREBY_DAK_CAP_USER_DATA_READ = UINT64_C(1) << 3,
    POTREBY_DAK_CAP_USER_DATA_WRITE = UINT64_C(1) << 4
} PotrebyDakSessionCapability;

#define POTREBY_DAK_CAP_KNOWN_MASK UINT64_C(0x1F)
#define POTREBY_DAK_CAP_ACTIVE_REQUIRED UINT64_C(0x07)

typedef enum PotrebyDakSessionStatus {
    POTREBY_DAK_SESSION_OK = 0,
    POTREBY_DAK_SESSION_INVALID_ARGUMENT = -1,
    POTREBY_DAK_SESSION_ABI_MISMATCH = -2,
    POTREBY_DAK_SESSION_STALE_LEASE = -3,
    POTREBY_DAK_SESSION_ACCESS_DENIED = -4,
    POTREBY_DAK_SESSION_BAD_STATE = -5,
    POTREBY_DAK_SESSION_QUOTA_EXCEEDED = -6,
    POTREBY_DAK_SESSION_UNSUPPORTED = -7
} PotrebyDakSessionStatus;

typedef struct PotrebyDakSessionLease {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t state;
    uint32_t tick_rate_hz;
    uint64_t session_id;
    uint64_t session_generation;
    uint64_t authority_epoch;
    uint64_t capabilities;
    uint64_t surface_id;
    uint64_t surface_generation;
    uint32_t surface_width;
    uint32_t surface_height;
    uint32_t surface_pitch_bytes;
    uint32_t pixel_format;
    uint64_t surface_buffer_bytes;
    uint64_t max_surface_bytes;
    uint64_t max_memory_bytes;
    uint32_t max_input_events_per_tick;
    uint32_t max_render_commands;
    uint32_t max_frame_time_us;
    uint32_t max_cpu_time_us_per_tick;
    uint32_t max_workers;
    uint32_t reserved;
    uint64_t input_sequence_floor;
    uint64_t tick_id_floor;
} PotrebyDakSessionLease;

typedef struct PotrebyDakSessionGuard {
    PotrebyDakSessionLease lease;
    uint64_t last_input_sequence;
    uint64_t last_tick_id;
    uint32_t initialized;
    uint32_t reserved;
} PotrebyDakSessionGuard;

typedef struct PotrebyDakInputBatch {
    uint64_t session_id;
    uint64_t session_generation;
    uint64_t authority_epoch;
    uint64_t sequence;
    uint64_t tick_id;
    uint32_t event_count;
    uint32_t reserved;
} PotrebyDakInputBatch;

typedef struct PotrebyDakPresentRequest {
    uint64_t session_id;
    uint64_t session_generation;
    uint64_t authority_epoch;
    uint64_t surface_id;
    uint64_t surface_generation;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_bytes;
    uint32_t pixel_format;
    uint64_t buffer_bytes;
    uint32_t render_command_count;
    uint32_t frame_time_us;
} PotrebyDakPresentRequest;

typedef struct PotrebyDakUsageSample {
    uint64_t session_id;
    uint64_t session_generation;
    uint64_t authority_epoch;
    uint64_t tick_id;
    uint64_t resident_memory_bytes;
    uint64_t surface_bytes;
    uint32_t cpu_time_us;
    uint32_t worker_count;
} PotrebyDakUsageSample;

enum {
    POTREBY_DAK_USAGE_MEMORY = 1u << 0,
    POTREBY_DAK_USAGE_SURFACE = 1u << 1,
    POTREBY_DAK_USAGE_CPU = 1u << 2,
    POTREBY_DAK_USAGE_WORKERS = 1u << 3
};

/* The lease must originate from the trusted DAK host provider. These checks
   validate its ABI, scope, generations and budgets; they do not authenticate it. */
PotrebyDakSessionStatus potreby_dak_session_guard_init(
    PotrebyDakSessionGuard *guard,
    const PotrebyDakSessionLease *lease
);
PotrebyDakSessionStatus potreby_dak_session_guard_refresh(
    PotrebyDakSessionGuard *guard,
    const PotrebyDakSessionLease *lease
);
PotrebyDakSessionStatus potreby_dak_session_admit_input(
    PotrebyDakSessionGuard *guard,
    const PotrebyDakInputBatch *batch
);
PotrebyDakSessionStatus potreby_dak_session_admit_present(
    const PotrebyDakSessionGuard *guard,
    const PotrebyDakPresentRequest *request
);
PotrebyDakSessionStatus potreby_dak_session_check_usage(
    const PotrebyDakSessionGuard *guard,
    const PotrebyDakUsageSample *sample,
    uint32_t *out_exceeded_mask
);
const char *potreby_dak_session_status_name(PotrebyDakSessionStatus status);

#ifdef __cplusplus
}
#endif
#endif
