#ifndef DAK_CONTINUUM_STATE_H
#define DAK_CONTINUUM_STATE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CONTINUUM_ABI_VERSION 1u
#define DAK_CONTINUUM_K3_RADIX 1000u
#define DAK_CONTINUUM_EVENT_CAPACITY 16u
#define DAK_CONTINUUM_DIGEST_BYTES 32u

typedef enum dak_continuum_result {
    DAK_CONTINUUM_OK = 0,
    DAK_CONTINUUM_INVALID_ARGUMENT = 1,
    DAK_CONTINUUM_ABI_MISMATCH = 2,
    DAK_CONTINUUM_OUT_OF_RANGE = 3,
    DAK_CONTINUUM_NO_MEMORY = 4,
    DAK_CONTINUUM_STALE_VIEW = 5
} dak_continuum_result;

typedef enum dak_provider_status {
    DAK_PROVIDER_UNKNOWN = 0,
    DAK_PROVIDER_AVAILABLE = 1,
    DAK_PROVIDER_STALE = 2,
    DAK_PROVIDER_UNAVAILABLE = 3,
    DAK_PROVIDER_FAILED = 4
} dak_provider_status;

typedef enum dak_continuum_provider {
    DAK_PROVIDER_DAK = 1,
    DAK_PROVIDER_PYTYLIKI = 2,
    DAK_PROVIDER_VENTUSAMPLE = 3,
    DAK_PROVIDER_KASKAD = 4,
    DAK_PROVIDER_OPLAGUE = 5,
    DAK_PROVIDER_REAPER = 6
} dak_continuum_provider;

enum {
    DAK_PROCESSOR_FIELD_CPU_LOAD = 1u << 0,
    DAK_PROCESSOR_FIELD_LOGICAL_CPUS = 1u << 1,
    DAK_PROCESSOR_FIELD_MEMORY = 1u << 2,
    DAK_PROCESSOR_FIELD_TEMPERATURE = 1u << 3
};

enum {
    DAK_AUDIO_FIELD_FORMAT = 1u << 0,
    DAK_AUDIO_FIELD_POSITION = 1u << 1,
    DAK_AUDIO_FIELD_LEVELS = 1u << 2,
    DAK_AUDIO_FIELD_BUFFER_TOKEN = 1u << 3
};

enum {
    DAK_MATH_FIELD_VALUE_I64 = 1u << 0,
    DAK_MATH_FIELD_STRUCTURE = 1u << 1
};

enum {
    DAK_EVIDENCE_FIELD_COUNTS = 1u << 0,
    DAK_EVIDENCE_FIELD_DIGEST = 1u << 1
};

enum {
    DAK_DEVICE_FIELD_DISPLAY = 1u << 0,
    DAK_DEVICE_FIELD_DENSITY = 1u << 1,
    DAK_DEVICE_FIELD_KEYBOARD = 1u << 2,
    DAK_DEVICE_FIELD_POINTER = 1u << 3,
    DAK_DEVICE_FIELD_EXTERNAL_DISPLAY = 1u << 4,
    DAK_DEVICE_FIELD_BATTERY = 1u << 5,
    DAK_DEVICE_FIELD_THERMAL = 1u << 6,
    DAK_DEVICE_FIELD_REDUCED_MOTION = 1u << 7
};

typedef enum dak_thermal_state {
    DAK_THERMAL_UNKNOWN = 0,
    DAK_THERMAL_NORMAL = 1,
    DAK_THERMAL_MODERATE = 2,
    DAK_THERMAL_SERIOUS = 3,
    DAK_THERMAL_CRITICAL = 4,
    DAK_THERMAL_EMERGENCY = 5,
    DAK_THERMAL_SHUTDOWN = 6
} dak_thermal_state;

typedef enum dak_form_factor {
    DAK_FORM_FACTOR_UNKNOWN = 0,
    DAK_FORM_FACTOR_PHONE = 1,
    DAK_FORM_FACTOR_TABLET = 2,
    DAK_FORM_FACTOR_DESKTOP = 3
} dak_form_factor;

typedef enum dak_policy_decision {
    DAK_POLICY_UNDECIDED = 0,
    DAK_POLICY_ALLOW = 1,
    DAK_POLICY_DENY = 2,
    DAK_POLICY_REQUIRE_CONSENT = 3,
    DAK_POLICY_DEFER = 4
} dak_policy_decision;

enum {
    DAK_RENDER_REASON_CPU_PRESSURE = 1u << 0,
    DAK_RENDER_REASON_THERMAL = 1u << 1,
    DAK_RENDER_REASON_LOW_BATTERY = 1u << 2
};

typedef struct dak_processor_snapshot_v1 {
    uint32_t struct_size;
    uint32_t status;
    uint32_t valid_fields;
    uint32_t logical_cpu_count;
    uint64_t source_timestamp_ns;
    uint64_t memory_total_bytes;
    uint64_t memory_available_bytes;
    uint32_t cpu_load_permille;
    int32_t cpu_temperature_millic;
    uint32_t reserved[2];
} dak_processor_snapshot_v1;

typedef struct dak_audio_snapshot_v1 {
    uint32_t struct_size;
    uint32_t status;
    uint32_t valid_fields;
    uint32_t sample_rate_hz;
    uint32_t channels;
    uint32_t reserved;
    uint64_t source_timestamp_ns;
    uint64_t buffer_token;
    uint64_t buffer_generation;
    uint64_t frame_count;
    double peak;
    double rms;
} dak_audio_snapshot_v1;

typedef struct dak_math_snapshot_v1 {
    uint32_t struct_size;
    uint32_t status;
    uint32_t valid_fields;
    uint32_t radix;
    uint32_t depth;
    uint32_t coefficient_count;
    uint64_t source_timestamp_ns;
    int64_t value_i64;
} dak_math_snapshot_v1;

typedef struct dak_evidence_snapshot_v1 {
    uint32_t struct_size;
    uint32_t status;
    uint32_t valid_fields;
    uint32_t item_count;
    uint64_t source_timestamp_ns;
    uint64_t inspected_bytes;
    uint8_t digest[DAK_CONTINUUM_DIGEST_BYTES];
} dak_evidence_snapshot_v1;

typedef struct dak_policy_snapshot_v1 {
    uint32_t struct_size;
    uint32_t status;
    uint32_t decision;
    uint32_t explanation_code;
    uint64_t source_timestamp_ns;
    uint64_t policy_epoch;
} dak_policy_snapshot_v1;

typedef struct dak_device_context_v1 {
    uint32_t struct_size;
    uint32_t status;
    uint32_t valid_fields;
    uint32_t width_px;
    uint32_t height_px;
    uint32_t density_dpi;
    uint32_t battery_percent;
    uint32_t charging;
    uint32_t thermal_state;
    uint32_t hardware_keyboard;
    uint32_t pointing_device;
    uint32_t external_display;
    uint32_t reduce_motion;
    uint64_t source_timestamp_ns;
} dak_device_context_v1;

typedef struct dak_layout_policy_v1 {
    uint32_t form_factor;
    uint32_t max_expanded_k3_depth;
    uint32_t grid_columns;
    uint32_t touch_target_dp;
    uint32_t reduce_motion;
    uint32_t reserved[3];
} dak_layout_policy_v1;

typedef struct dak_render_budget_v1 {
    uint32_t complexity_permille;
    uint32_t target_frame_rate_hz;
    uint32_t reason_mask;
    uint32_t reserved;
} dak_render_budget_v1;

typedef struct dak_continuum_event_v1 {
    uint64_t sequence;
    uint64_t timestamp_ns;
    uint32_t source;
    uint32_t code;
    uint32_t provider_status;
    uint32_t flags;
    int64_t value_i64;
} dak_continuum_event_v1;

/*
 * ABI v1 contains no pointers. Audio payloads remain owned by VentuSample;
 * buffer_token is an opaque, generation-bound handle, never an address.
 */
typedef struct dak_global_state_v1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t generation;
    uint64_t session_epoch;
    uint64_t updated_at_ns;
    dak_processor_snapshot_v1 processor;
    dak_audio_snapshot_v1 audio;
    dak_math_snapshot_v1 math;
    dak_evidence_snapshot_v1 evidence;
    dak_policy_snapshot_v1 policy;
    dak_device_context_v1 device;
    dak_layout_policy_v1 layout;
    dak_render_budget_v1 render_budget;
    uint64_t last_event_sequence;
    uint32_t event_count;
    uint32_t next_event_index;
    dak_continuum_event_v1 events[DAK_CONTINUUM_EVENT_CAPACITY];
} dak_global_state_v1;

typedef struct dak_global_state_store dak_global_state_store;

typedef struct dak_global_state_view {
    const dak_global_state_v1 *snapshot;
    dak_global_state_store *store;
    uint32_t slot;
    uint32_t reserved;
} dak_global_state_view;

typedef enum dak_continuum_layout_offset {
    DAK_LAYOUT_OFFSET_STRUCT_SIZE = 0,
    DAK_LAYOUT_OFFSET_GENERATION,
    DAK_LAYOUT_OFFSET_SESSION_EPOCH,
    DAK_LAYOUT_OFFSET_UPDATED_AT,
    DAK_LAYOUT_OFFSET_PROCESSOR_STATUS,
    DAK_LAYOUT_OFFSET_PROCESSOR_VALID_FIELDS,
    DAK_LAYOUT_OFFSET_CPU_LOAD_PERMILLE,
    DAK_LAYOUT_OFFSET_LOGICAL_CPU_COUNT,
    DAK_LAYOUT_OFFSET_MEMORY_TOTAL_BYTES,
    DAK_LAYOUT_OFFSET_MEMORY_AVAILABLE_BYTES,
    DAK_LAYOUT_OFFSET_AUDIO_STATUS,
    DAK_LAYOUT_OFFSET_AUDIO_VALID_FIELDS,
    DAK_LAYOUT_OFFSET_AUDIO_SAMPLE_RATE,
    DAK_LAYOUT_OFFSET_AUDIO_CHANNELS,
    DAK_LAYOUT_OFFSET_AUDIO_FRAME_COUNT,
    DAK_LAYOUT_OFFSET_AUDIO_PEAK,
    DAK_LAYOUT_OFFSET_AUDIO_RMS,
    DAK_LAYOUT_OFFSET_MATH_STATUS,
    DAK_LAYOUT_OFFSET_MATH_VALID_FIELDS,
    DAK_LAYOUT_OFFSET_MATH_DEPTH,
    DAK_LAYOUT_OFFSET_MATH_COEFFICIENT_COUNT,
    DAK_LAYOUT_OFFSET_EVIDENCE_STATUS,
    DAK_LAYOUT_OFFSET_EVIDENCE_VALID_FIELDS,
    DAK_LAYOUT_OFFSET_EVIDENCE_ITEM_COUNT,
    DAK_LAYOUT_OFFSET_EVIDENCE_INSPECTED_BYTES,
    DAK_LAYOUT_OFFSET_POLICY_STATUS,
    DAK_LAYOUT_OFFSET_POLICY_DECISION,
    DAK_LAYOUT_OFFSET_DEVICE_STATUS,
    DAK_LAYOUT_OFFSET_DEVICE_VALID_FIELDS,
    DAK_LAYOUT_OFFSET_DEVICE_WIDTH_PX,
    DAK_LAYOUT_OFFSET_DEVICE_HEIGHT_PX,
    DAK_LAYOUT_OFFSET_DEVICE_DENSITY_DPI,
    DAK_LAYOUT_OFFSET_FORM_FACTOR,
    DAK_LAYOUT_OFFSET_MAX_K3_DEPTH,
    DAK_LAYOUT_OFFSET_GRID_COLUMNS,
    DAK_LAYOUT_OFFSET_RENDER_COMPLEXITY,
    DAK_LAYOUT_OFFSET_RENDER_FRAME_RATE,
    DAK_LAYOUT_OFFSET_LAST_EVENT_SEQUENCE,
    DAK_LAYOUT_OFFSET_COUNT
} dak_continuum_layout_offset;

dak_global_state_store *dak_global_state_create(uint64_t session_epoch);
void dak_global_state_destroy(dak_global_state_store *store);

dak_continuum_result dak_global_state_acquire(
    dak_global_state_store *store,
    dak_global_state_view *out_view);
dak_continuum_result dak_global_state_release(dak_global_state_view *view);
/* JNI/FFI companion for releasing a pinned direct-buffer view by its address. */
dak_continuum_result dak_global_state_release_snapshot(
    dak_global_state_store *store,
    const dak_global_state_v1 *snapshot);

dak_continuum_result dak_global_state_publish_processor(
    dak_global_state_store *store,
    const dak_processor_snapshot_v1 *snapshot);
dak_continuum_result dak_global_state_publish_audio(
    dak_global_state_store *store,
    const dak_audio_snapshot_v1 *snapshot);
dak_continuum_result dak_global_state_publish_math(
    dak_global_state_store *store,
    const dak_math_snapshot_v1 *snapshot);
dak_continuum_result dak_global_state_publish_evidence(
    dak_global_state_store *store,
    const dak_evidence_snapshot_v1 *snapshot);
dak_continuum_result dak_global_state_publish_policy(
    dak_global_state_store *store,
    const dak_policy_snapshot_v1 *snapshot);
dak_continuum_result dak_global_state_publish_device(
    dak_global_state_store *store,
    const dak_device_context_v1 *context);
dak_continuum_result dak_global_state_publish_event(
    dak_global_state_store *store,
    const dak_continuum_event_v1 *event);

dak_continuum_result dak_global_state_read_events(
    const dak_global_state_v1 *snapshot,
    uint64_t after_sequence,
    dak_continuum_event_v1 *out_events,
    size_t out_capacity,
    size_t *out_count,
    uint64_t *out_next_sequence,
    uint64_t *out_dropped_count);

uint32_t dak_k3_depth_u64(uint64_t magnitude);
uint32_t dak_k3_depth_i64(int64_t value);
int dak_layout_expands_k3_depth(const dak_layout_policy_v1 *policy, uint32_t depth);
/* Compute a readable card-grid column count within the platform policy. */
uint32_t dak_layout_grid_columns_for_width(
    const dak_layout_policy_v1 *policy,
    uint32_t available_width_dp,
    uint32_t min_card_width_dp,
    uint32_t gap_dp);
size_t dak_global_state_size(void);
size_t dak_global_state_layout_offset_count(void);
dak_continuum_result dak_global_state_layout_offsets(
    uint32_t *out_offsets,
    size_t capacity);

#ifdef __cplusplus
}
#endif

#endif
