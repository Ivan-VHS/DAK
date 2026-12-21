#ifndef DAK_PRIVACY_GUARD_H
#define DAK_PRIVACY_GUARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "event_journal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PRIVACY_GUARD_VERSION 1u
#define DAK_PRIVACY_MAX_OBSERVATIONS 256u
#define DAK_PRIVACY_MAX_FINDINGS 128u
#define DAK_PRIVACY_SUBJECT_CAPACITY 64u
#define DAK_PRIVACY_DETAIL_CAPACITY 96u
#define DAK_PRIVACY_HASH_SIZE 32u
#define DAK_PRIVACY_SUBSYSTEM_ID UINT32_C(0x50524956)

typedef enum {
    DAK_PRIVACY_OK = 0,
    DAK_PRIVACY_INVALID_ARGUMENT = 1,
    DAK_PRIVACY_LIMIT_EXCEEDED = 2,
    DAK_PRIVACY_ACTION_DENIED = 3,
    DAK_PRIVACY_INTEGRITY_FAILURE = 4,
    DAK_PRIVACY_CALLBACK_FAILED = 5,
    DAK_PRIVACY_EVENT_JOURNAL_FAILED = 6
} dak_privacy_status;

typedef enum {
    DAK_PRIVACY_INFO = 1,
    DAK_PRIVACY_WARNING = 2,
    DAK_PRIVACY_CRITICAL = 3
} dak_privacy_severity;

/* Flags describe metadata supplied by a trusted, read-only platform adapter. */
enum {
    DAK_PRIVACY_OBS_HIDDEN = UINT32_C(1) << 0,
    DAK_PRIVACY_OBS_UNSIGNED = UINT32_C(1) << 1,
    DAK_PRIVACY_OBS_PRIVILEGED = UINT32_C(1) << 2,
    DAK_PRIVACY_OBS_USER_APPROVED = UINT32_C(1) << 3,
    DAK_PRIVACY_OBS_REMOTE_CONTROL = UINT32_C(1) << 4,
    DAK_PRIVACY_OBS_USER_INSTALLED = UINT32_C(1) << 5,
    DAK_PRIVACY_OBS_SYSTEM_COMPONENT = UINT32_C(1) << 6,
    DAK_PRIVACY_OBS_GRANTED = UINT32_C(1) << 7,
    DAK_PRIVACY_OBS_USER_CONSENTED = UINT32_C(1) << 8,
    DAK_PRIVACY_OBS_ACCESS_ACTIVE = UINT32_C(1) << 9,
    DAK_PRIVACY_OBS_VISIBLE_INDICATOR = UINT32_C(1) << 10,
    DAK_PRIVACY_OBS_ENABLED = UINT32_C(1) << 11,
    DAK_PRIVACY_OBS_TRUSTED = UINT32_C(1) << 12,
    DAK_PRIVACY_OBS_EXTERNAL = UINT32_C(1) << 13,
    DAK_PRIVACY_OBS_SECRET_PRESENT = UINT32_C(1) << 14,
    DAK_PRIVACY_OBS_PLAINTEXT = UINT32_C(1) << 15,
    DAK_PRIVACY_OBS_WORLD_READABLE = UINT32_C(1) << 16,
    DAK_PRIVACY_OBS_CLOUD_SYNCED = UINT32_C(1) << 17,
    DAK_PRIVACY_OBS_OS_TRACKER_ALERT = UINT32_C(1) << 18,
    DAK_PRIVACY_OBS_REPEATED = UINT32_C(1) << 19,
    DAK_PRIVACY_OBS_OWNER_KNOWN = UINT32_C(1) << 20,
    DAK_PRIVACY_OBS_USER_DISMISSED = UINT32_C(1) << 21
};

typedef struct {
    uint64_t object_id;
    uint64_t observed_at_ms;
    uint32_t flags;
    char subject[DAK_PRIVACY_SUBJECT_CAPACITY];
    char detail[DAK_PRIVACY_DETAIL_CAPACITY];
} dak_privacy_observation;

typedef struct {
    uint32_t rule_id;
    dak_privacy_severity severity;
    char subject[DAK_PRIVACY_SUBJECT_CAPACITY];
    char detail[DAK_PRIVACY_DETAIL_CAPACITY];
} dak_privacy_finding;

typedef struct {
    dak_privacy_finding findings[DAK_PRIVACY_MAX_FINDINGS];
    size_t count;
    size_t dropped_count;
} dak_privacy_report;

typedef struct {
    uint64_t timestamp_ms;
    uint32_t event_type;
    uint32_t severity;
    char actor[DAK_PRIVACY_SUBJECT_CAPACITY];
    char action[DAK_PRIVACY_DETAIL_CAPACITY];
    uint8_t previous_hash[DAK_PRIVACY_HASH_SIZE];
    uint8_t record_hash[DAK_PRIVACY_HASH_SIZE];
} dak_privacy_evidence_record;

/* Returns 1 on success and writes exactly 32 SHA-256 bytes; returns 0 on failure. */
typedef int (*dak_privacy_sha256_fn)(
    const uint8_t *data,
    size_t data_size,
    uint8_t digest[DAK_PRIVACY_HASH_SIZE],
    void *context
);

/* The adapter must apply only the requested privacy controls on this device. */
typedef int (*dak_privacy_lock_apply_fn)(uint32_t resource_mask, void *context);

enum {
    DAK_PRIVACY_LOCK_CAMERA = UINT32_C(1) << 0,
    DAK_PRIVACY_LOCK_MICROPHONE = UINT32_C(1) << 1,
    DAK_PRIVACY_LOCK_LOCATION = UINT32_C(1) << 2,
    DAK_PRIVACY_LOCK_ALL = DAK_PRIVACY_LOCK_CAMERA |
                           DAK_PRIVACY_LOCK_MICROPHONE |
                           DAK_PRIVACY_LOCK_LOCATION
};

/*
 * All audit functions analyze caller-supplied metadata snapshots. They do not
 * enumerate processes, inspect files, probe networks, access sensors, read
 * credentials, or contact remote systems.
 */
dak_privacy_status dak_spyware_process_audit(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report);
dak_privacy_status dak_hidden_app_detector(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report);
dak_privacy_status dak_permission_auditor(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report);
dak_privacy_status dak_startup_persistence_scan(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report);
dak_privacy_status dak_network_connection_audit(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report);
dak_privacy_status dak_camera_access_monitor(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report);
dak_privacy_status dak_microphone_access_monitor(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report);
dak_privacy_status dak_location_access_audit(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report);
dak_privacy_status dak_credential_exposure_check(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report);
dak_privacy_status dak_unauthorized_access_alert(
    const dak_privacy_report *report,
    dak_event_journal *journal,
    uint64_t monotonic_ticks);
dak_privacy_status dak_tracking_device_detector(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report);
dak_privacy_status dak_evidence_integrity_guard(
    const dak_privacy_evidence_record *record,
    const uint8_t expected_previous_hash[DAK_PRIVACY_HASH_SIZE],
    dak_privacy_sha256_fn sha256,
    void *context);

/*
 * A privacy lock is never automatic. All three authorization facts must come
 * from the trusted, visible UI/platform path before the adapter is invoked.
 */
dak_privacy_status dak_emergency_privacy_lock(
    uint32_t resource_mask,
    bool owner_confirmed,
    bool interactive_confirmation,
    bool visible_feedback_enabled,
    dak_privacy_lock_apply_fn apply,
    void *context);

const char *dak_privacy_status_name(dak_privacy_status status);

#ifdef __cplusplus
}
#endif

#endif
