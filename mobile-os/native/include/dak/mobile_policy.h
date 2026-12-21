#ifndef DAK_MOBILE_POLICY_H
#define DAK_MOBILE_POLICY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MOBILE_POLICY_ABI_VERSION 1u
#define DAK_MOBILE_MAX_COLLECTION_LINKS 1024u
#define DAK_MOBILE_AUDIT_KIND_COUNT 7u
#define DAK_MOBILE_OUTBOX_MIN_UNDO_MS UINT64_C(5000)
#define DAK_MOBILE_OUTBOX_MAX_UNDO_MS UINT64_C(10000)
#define DAK_MOBILE_CONTEXT_MIN_HOLD_MS UINT64_C(180000)
#define DAK_MOBILE_CONTEXT_MAX_HOLD_MS UINT64_C(300000)
#define DAK_MOBILE_FOCUS_REPEAT_WINDOW_MS UINT64_C(180000)
#define DAK_MOBILE_HIBERNATE_DAYS UINT64_C(14)
#define DAK_MOBILE_SUBSCRIPTION_REMINDER_SECONDS UINT64_C(172800)
#define DAK_MOBILE_VISION_MAX_DOCUMENT_BYTES UINT64_C(16777216)

typedef enum dak_mobile_status {
    DAK_MOBILE_OK = 0,
    DAK_MOBILE_INVALID_ARGUMENT = 1,
    DAK_MOBILE_OUT_OF_RANGE = 2,
    DAK_MOBILE_STATE_CONFLICT = 3,
    DAK_MOBILE_CAPACITY = 4,
    DAK_MOBILE_NOT_READY = 5
} dak_mobile_status;

typedef enum dak_mobile_feature {
    DAK_MOBILE_FEATURE_CONTEXT_QUIET = 1,
    DAK_MOBILE_FEATURE_OUTBOX = 2,
    DAK_MOBILE_FEATURE_POWER_BUDGET = 3,
    DAK_MOBILE_FEATURE_GHOST_COLLECTIONS = 4,
    DAK_MOBILE_FEATURE_ONE_HAND = 5,
    DAK_MOBILE_FEATURE_PRIVACY_AUDIT = 6,
    DAK_MOBILE_FEATURE_FOCUS_CAPSULE = 7,
    DAK_MOBILE_FEATURE_LOCAL_VISION = 8,
    DAK_MOBILE_FEATURE_COLOR_ENGINE = 9,
    DAK_MOBILE_FEATURE_SANDBOX = 10,
    DAK_MOBILE_FEATURE_HIBERNATION = 11,
    DAK_MOBILE_FEATURE_SUBSCRIPTION_LEDGER = 12,
    DAK_MOBILE_FEATURE_SIMPLICITY = 13
} dak_mobile_feature;

/* Context quiet mode: two independent evidence classes are required. */
enum {
    DAK_CONTEXT_SOURCE_BLUETOOTH_BEACON = 1u << 0,
    DAK_CONTEXT_SOURCE_WIFI_PROFILE = 1u << 1,
    DAK_CONTEXT_SOURCE_CALENDAR = 1u << 2,
    DAK_CONTEXT_SOURCE_STATIONARY_MOTION = 1u << 3,
    DAK_CONTEXT_SOURCE_BEDTIME_SCHEDULE = 1u << 4
};

typedef struct dak_mobile_context_input_v1 {
    uint32_t observed_sources;
    uint32_t active_sources;
    uint64_t monotonic_ms;
    uint64_t enter_hold_ms;
    uint64_t exit_hold_ms;
} dak_mobile_context_input_v1;

typedef struct dak_mobile_context_state_v1 {
    uint32_t initialized;
    uint32_t quiet_enabled;
    uint32_t candidate_quiet;
    uint32_t reserved;
    uint64_t candidate_since_ms;
    uint64_t last_observed_ms;
} dak_mobile_context_state_v1;

dak_mobile_status dak_mobile_context_update(
    dak_mobile_context_state_v1 *state,
    const dak_mobile_context_input_v1 *input,
    uint32_t *quiet_enabled_out);

/* Outbox: the transport may be entered only after READY has been claimed. */
typedef enum dak_mobile_outbox_state {
    DAK_OUTBOX_EMPTY = 0,
    DAK_OUTBOX_QUEUED = 1,
    DAK_OUTBOX_READY = 2,
    DAK_OUTBOX_IN_FLIGHT = 3,
    DAK_OUTBOX_SENT = 4,
    DAK_OUTBOX_CANCELLED = 5
} dak_mobile_outbox_state;

typedef struct dak_mobile_outbox_item_v1 {
    uint64_t item_id;
    uint64_t created_at_ms;
    uint64_t send_after_ms;
    uint32_t state;
    uint32_t reserved;
} dak_mobile_outbox_item_v1;

dak_mobile_status dak_mobile_outbox_enqueue(
    dak_mobile_outbox_item_v1 *item,
    uint64_t item_id,
    uint64_t now_ms,
    uint64_t undo_window_ms);
dak_mobile_status dak_mobile_outbox_poll(
    dak_mobile_outbox_item_v1 *item,
    uint64_t now_ms);
dak_mobile_status dak_mobile_outbox_cancel(dak_mobile_outbox_item_v1 *item);
dak_mobile_status dak_mobile_outbox_claim(dak_mobile_outbox_item_v1 *item);
dak_mobile_status dak_mobile_outbox_complete(dak_mobile_outbox_item_v1 *item, uint32_t success);

/* Power budget: policy only grants within explicit per-window budgets. */
typedef enum dak_mobile_job_class {
    DAK_JOB_CRITICAL_NOTIFICATION = 1,
    DAK_JOB_SYNC = 2,
    DAK_JOB_INDEXING = 3
} dak_mobile_job_class;

typedef enum dak_mobile_thermal_state {
    DAK_THERMAL_NORMAL = 0,
    DAK_THERMAL_LIGHT = 1,
    DAK_THERMAL_MODERATE = 2,
    DAK_THERMAL_SERIOUS = 3,
    DAK_THERMAL_CRITICAL = 4
} dak_mobile_thermal_state;

enum {
    DAK_POWER_REASON_LOW_BATTERY = 1u << 0,
    DAK_POWER_REASON_THERMAL = 1u << 1,
    DAK_POWER_REASON_METERED = 1u << 2,
    DAK_POWER_REASON_DATA_SAVER = 1u << 3,
    DAK_POWER_REASON_TIME_BUDGET = 1u << 4,
    DAK_POWER_REASON_BYTE_BUDGET = 1u << 5
};

typedef struct dak_mobile_power_request_v1 {
    uint32_t job_class;
    uint32_t battery_permille;
    uint32_t thermal_state;
    uint32_t metered_network;
    uint32_t data_saver;
    uint32_t reserved;
    uint64_t requested_runtime_ms;
    uint64_t requested_bytes;
    uint64_t remaining_runtime_ms;
    uint64_t remaining_bytes;
} dak_mobile_power_request_v1;

typedef struct dak_mobile_power_grant_v1 {
    uint32_t granted;
    uint32_t reason_mask;
    uint64_t runtime_ms;
    uint64_t bytes;
} dak_mobile_power_grant_v1;

dak_mobile_status dak_mobile_power_evaluate(
    const dak_mobile_power_request_v1 *request,
    dak_mobile_power_grant_v1 *grant);

/* Ghost collections store only stable IDs; original paths remain owned by VFS. */
enum { DAK_FILE_LINK_ORIGINAL_MISSING = 1u << 0 };
typedef struct dak_mobile_file_link_v1 {
    uint64_t file_id;
    uint64_t collection_id;
    uint32_t flags;
    uint32_t reserved;
} dak_mobile_file_link_v1;

dak_mobile_status dak_mobile_collection_add(
    dak_mobile_file_link_v1 *links,
    size_t capacity,
    size_t *count,
    uint64_t file_id,
    uint64_t collection_id,
    uint32_t original_present);
dak_mobile_status dak_mobile_collection_remove(
    dak_mobile_file_link_v1 *links,
    size_t capacity,
    size_t *count,
    uint64_t file_id,
    uint64_t collection_id);
dak_mobile_status dak_mobile_collection_mark_original_deleted(
    dak_mobile_file_link_v1 *links,
    size_t capacity,
    size_t count,
    uint64_t file_id,
    size_t *marked_count);

/* One-hand layout consumes a confidence value produced by the platform host. */
typedef enum dak_mobile_grip_side {
    DAK_GRIP_NONE = 0,
    DAK_GRIP_LEFT = 1,
    DAK_GRIP_RIGHT = 2
} dak_mobile_grip_side;

typedef struct dak_mobile_one_hand_profile_v1 {
    uint32_t active;
    uint32_t side;
    uint32_t touch_scale_permille;
    uint32_t reserved;
} dak_mobile_one_hand_profile_v1;

dak_mobile_status dak_mobile_one_hand_evaluate(
    uint32_t grip_side,
    uint32_t grip_confidence_permille,
    dak_mobile_one_hand_profile_v1 *profile);

/* Privacy audit retains aggregate counts only, never clipboard/location contents. */
typedef enum dak_mobile_audit_kind {
    DAK_AUDIT_CLIPBOARD_READ = 0,
    DAK_AUDIT_LOCATION_FOREGROUND = 1,
    DAK_AUDIT_LOCATION_BACKGROUND = 2,
    DAK_AUDIT_CAMERA_OPEN = 3,
    DAK_AUDIT_MICROPHONE_OPEN = 4,
    DAK_AUDIT_SCREEN_WAKE = 5,
    DAK_AUDIT_SENSOR_ACCESS = 6
} dak_mobile_audit_kind;

typedef struct dak_mobile_audit_counter_v1 {
    uint64_t app_id;
    uint64_t day_id;
    uint64_t counts[DAK_MOBILE_AUDIT_KIND_COUNT];
} dak_mobile_audit_counter_v1;

dak_mobile_status dak_mobile_audit_record(
    dak_mobile_audit_counter_v1 *counter,
    uint64_t app_id,
    uint64_t day_id,
    uint32_t kind);

/* Focus Capsule permits explicit allow-list entries and verified repeat calls. */
typedef struct dak_mobile_focus_state_v1 {
    uint64_t last_caller_token;
    uint64_t last_call_ms;
    uint32_t has_last_call;
    uint32_t reserved;
} dak_mobile_focus_state_v1;

typedef enum dak_mobile_call_decision {
    DAK_CALL_ALLOW = 1,
    DAK_CALL_DIGEST = 2
} dak_mobile_call_decision;

dak_mobile_status dak_mobile_focus_evaluate_call(
    dak_mobile_focus_state_v1 *state,
    uint32_t focus_active,
    uint32_t allow_listed,
    uint64_t opaque_caller_token,
    uint64_t now_ms,
    uint32_t *decision_out);

/* Local Vision admission; inference is supplied by a separately verified model. */
typedef struct dak_mobile_vision_request_v1 {
    uint64_t document_bytes;
    uint64_t max_document_bytes;
    uint32_t model_ready;
    uint32_t local_only;
} dak_mobile_vision_request_v1;

dak_mobile_status dak_mobile_vision_admit(
    const dak_mobile_vision_request_v1 *request);

/* Color profile hints are bounded; the display backend performs the transform. */
typedef struct dak_mobile_color_profile_v1 {
    uint32_t warmth_permille;
    uint32_t white_luma_permille;
    uint32_t black_luma_permille;
    uint32_t contrast_trim_permille;
} dak_mobile_color_profile_v1;

dak_mobile_status dak_mobile_color_evaluate(
    uint32_t ambient_lux,
    uint32_t minute_of_day,
    uint32_t user_strength_permille,
    dak_mobile_color_profile_v1 *profile);

/* Sandbox is fail-closed unless isolation is verified by the native host. */
enum {
    DAK_SANDBOX_CAP_FILES_READ = 1u << 0,
    DAK_SANDBOX_CAP_NETWORK = 1u << 1,
    DAK_SANDBOX_CAP_CAMERA = 1u << 2,
    DAK_SANDBOX_CAP_MICROPHONE = 1u << 3,
    DAK_SANDBOX_CAP_CONTACTS = 1u << 4,
    DAK_SANDBOX_CAP_SMS = 1u << 5
};

typedef struct dak_mobile_sandbox_request_v1 {
    uint32_t isolation_ready;
    uint32_t requested_capabilities;
    uint32_t policy_capabilities;
    uint32_t user_approved_capabilities;
} dak_mobile_sandbox_request_v1;

typedef struct dak_mobile_sandbox_result_v1 {
    uint32_t launch_allowed;
    uint32_t granted_capabilities;
} dak_mobile_sandbox_result_v1;

dak_mobile_status dak_mobile_sandbox_evaluate(
    const dak_mobile_sandbox_request_v1 *request,
    dak_mobile_sandbox_result_v1 *result);

/* App hibernation requires a saved state and no active critical work. */
typedef struct dak_mobile_hibernation_request_v1 {
    uint64_t now_utc_seconds;
    uint64_t last_foreground_utc_seconds;
    uint32_t user_exempt;
    uint32_t active_call;
    uint32_t pending_critical_work;
    uint32_t state_saved;
} dak_mobile_hibernation_request_v1;

dak_mobile_status dak_mobile_hibernation_evaluate(
    const dak_mobile_hibernation_request_v1 *request,
    uint32_t *eligible_out);

/* Subscription reminders apply only to user-confirmed ledger records. */
dak_mobile_status dak_mobile_subscription_reminder_due(
    uint64_t now_utc_seconds,
    uint64_t billing_due_utc_seconds,
    uint32_t user_confirmed,
    uint32_t *due_out);

/* Simplicity mode is triggered only by explicit user settings or schedules. */
typedef struct dak_mobile_simplicity_request_v1 {
    uint32_t manual_enabled;
    uint32_t schedule_active;
    uint32_t user_comfort_trigger;
    uint32_t selected_app_count;
} dak_mobile_simplicity_request_v1;

typedef struct dak_mobile_simplicity_result_v1 {
    uint32_t enabled;
    uint32_t visible_app_count;
    uint32_t hide_badges;
    uint32_t large_text;
} dak_mobile_simplicity_result_v1;

dak_mobile_status dak_mobile_simplicity_evaluate(
    const dak_mobile_simplicity_request_v1 *request,
    dak_mobile_simplicity_result_v1 *result);

#ifdef __cplusplus
}
#endif

#endif
