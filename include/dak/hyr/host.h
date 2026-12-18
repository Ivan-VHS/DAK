#ifndef DAK_HYR_HOST_H
#define DAK_HYR_HOST_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_HYR_HOST_ABI_VERSION 1u
#define DAK_HYR_HOST_MAX_INPUTS 128u
#define DAK_HYR_HOST_MAX_STEPS 64u
#define DAK_HYR_HOST_MAX_FRAME_DELTA_NS UINT64_C(250000000)
#define DAK_HYR_HOST_MAX_DIMENSION 16384u
#define DAK_HYR_HOST_PIXEL_ARGB8888 1u

#define DAK_HYR_RIGHT_INPUT   (UINT64_C(1) << 0)
#define DAK_HYR_RIGHT_SIMULATE (UINT64_C(1) << 1)
#define DAK_HYR_RIGHT_RENDER  (UINT64_C(1) << 2)
#define DAK_HYR_RIGHT_PRESENT (UINT64_C(1) << 3)
#define DAK_HYR_RIGHTS_ALL (DAK_HYR_RIGHT_INPUT | DAK_HYR_RIGHT_SIMULATE | \
                            DAK_HYR_RIGHT_RENDER | DAK_HYR_RIGHT_PRESENT)

typedef enum dak_hyr_host_status {
    DAK_HYR_HOST_OK = 0,
    DAK_HYR_HOST_INVALID_ARGUMENT = -1,
    DAK_HYR_HOST_ABI_MISMATCH = -2,
    DAK_HYR_HOST_ACCESS_DENIED = -3,
    DAK_HYR_HOST_CLOCK_REGRESSION = -4,
    DAK_HYR_HOST_FRAME_DELTA_EXCEEDED = -5,
    DAK_HYR_HOST_INPUT_SEQUENCE_MISMATCH = -6,
    DAK_HYR_HOST_INVALID_INPUT = -7,
    DAK_HYR_HOST_PROVIDER_FAILURE = -8,
    DAK_HYR_HOST_ENGINE_FAILURE = -9,
    DAK_HYR_HOST_INVALID_SURFACE = -10,
    DAK_HYR_HOST_STALE_SESSION = -11,
    DAK_HYR_HOST_CAPACITY_EXCEEDED = -12,
    DAK_HYR_HOST_OVERFLOW = -13
} DakHyrHostStatus;

typedef enum dak_hyr_input_kind {
    DAK_HYR_INPUT_KEY = 1u,
    DAK_HYR_INPUT_BUTTON = 2u,
    DAK_HYR_INPUT_AXIS = 3u,
    DAK_HYR_INPUT_TOUCH = 4u,
    DAK_HYR_INPUT_SYSTEM_NAV = 5u
} DakHyrInputKind;

typedef struct dak_hyr_input_event {
    uint64_t sequence;
    uint64_t target_tick;
    uint32_t device_slot;
    uint32_t device_generation;
    uint32_t kind;
    uint32_t code;
    int32_t value;
    uint32_t reserved;
} DakHyrInputEvent;

typedef struct dak_hyr_surface {
    uint32_t *pixels;
    size_t buffer_bytes;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
    uint32_t pixel_format;
} DakHyrSurface;

typedef struct dak_hyr_step_report {
    uint32_t steps;
    uint64_t tick;
    uint64_t backlog;
} DakHyrStepReport;

typedef struct dak_hyr_frame_report {
    uint64_t frame_index;
    uint64_t tick;
    uint64_t last_input_sequence;
    uint32_t simulation_steps;
    uint32_t input_events;
    uint64_t backlog;
} DakHyrFrameReport;

/*
 * This table is supplied by the unprivileged host integration layer.
 *
 * authorize() must validate the current session generation, authority epoch
 * and requested rights against the host's process-owned capability broker.
 * read_input_batch() returns strictly ordered events after the supplied
 * sequence. submit_input_batch() must accept the complete batch or none.
 * advance() bridges to HYR/Reaper simulation; render() uses the engine's
 * renderer; acquire/present/release own only a host-side surface lease.
 *
 * Every callback returns zero on success. The provider owns context lifetime.
 */
typedef struct dak_hyr_host_ops {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;
    int (*authorize)(
        void *context,
        uint64_t session_id,
        uint64_t session_generation,
        uint64_t authority_epoch,
        uint64_t required_rights
    );
    int (*read_input_batch)(
        void *context,
        uint64_t after_sequence,
        uint64_t first_simulation_tick,
        uint32_t max_tick_lookahead,
        DakHyrInputEvent *events,
        uint32_t capacity,
        uint32_t *out_count
    );
    int (*submit_input_batch)(
        void *context,
        const DakHyrInputEvent *events,
        uint32_t count
    );
    int (*advance)(
        void *context,
        uint64_t elapsed_ns,
        uint32_t max_steps,
        DakHyrStepReport *out_report
    );
    int (*acquire_surface)(void *context, DakHyrSurface *out_surface);
    int (*render)(void *context, const DakHyrSurface *surface);
    int (*present)(void *context, const DakHyrSurface *surface);
    void (*release_surface)(void *context, const DakHyrSurface *surface);
} DakHyrHostOps;

typedef struct dak_hyr_host_session {
    DakHyrHostOps ops;
    uint64_t session_id;
    uint64_t session_generation;
    uint64_t authority_epoch;
    uint64_t last_clock_ns;
    uint64_t last_input_sequence;
    uint64_t current_tick;
    uint64_t frame_count;
    uint32_t active;
    uint32_t faulted;
} DakHyrHostSession;

DakHyrHostStatus dak_hyr_host_session_init(
    DakHyrHostSession *session,
    const DakHyrHostOps *ops,
    uint64_t session_id,
    uint64_t session_generation,
    uint64_t authority_epoch,
    uint64_t start_clock_ns,
    uint64_t initial_tick
);

DakHyrHostStatus dak_hyr_host_frame(
    DakHyrHostSession *session,
    uint64_t monotonic_now_ns,
    uint32_t max_steps,
    DakHyrFrameReport *out_report
);

DakHyrHostStatus dak_hyr_host_session_stop(DakHyrHostSession *session);

#ifdef __cplusplus
}
#endif

#endif
