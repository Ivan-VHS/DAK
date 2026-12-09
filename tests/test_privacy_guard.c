#include "privacy_guard.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void make_observation(
    dak_privacy_observation *observation,
    uint32_t flags,
    const char *subject) {
    memset(observation, 0, sizeof *observation);
    observation->object_id = 7u;
    observation->observed_at_ms = 100u;
    observation->flags = flags;
    (void)strncpy(observation->subject, subject, sizeof observation->subject - 1u);
    (void)strncpy(observation->detail, "test metadata", sizeof observation->detail - 1u);
}

static int fake_sha256(
    const uint8_t *data,
    size_t data_size,
    uint8_t digest[DAK_PRIVACY_HASH_SIZE],
    void *context) {
    size_t index;
    unsigned int *calls = (unsigned int *)context;

    if (data == NULL || data_size == 0u || digest == NULL || calls == NULL) {
        return 0;
    }

    ++(*calls);
    for (index = 0u; index < DAK_PRIVACY_HASH_SIZE; ++index) {
        digest[index] = 0u;
    }
    return 1;
}

typedef struct {
    unsigned int calls;
    uint32_t last_mask;
} lock_context;

static int apply_privacy_lock(uint32_t resource_mask, void *context) {
    lock_context *state = (lock_context *)context;

    if (state == NULL) {
        return 0;
    }
    ++state->calls;
    state->last_mask = resource_mask;
    return 1;
}

int main(void) {
    dak_privacy_observation observation;
    dak_privacy_report report;
    dak_event_record event_storage[4];
    dak_event_journal journal;
    dak_event_record stored_event;
    dak_privacy_evidence_record evidence;
    uint8_t previous_hash[DAK_PRIVACY_HASH_SIZE] = {0u};
    unsigned int hash_calls = 0u;
    lock_context lock_state = {0u, 0u};

    make_observation(&observation, DAK_PRIVACY_OBS_HIDDEN, "hidden-process");
    assert(dak_spyware_process_audit(&observation, 1u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 1u && report.findings[0].rule_id == 1001u);

    make_observation(&observation,
        DAK_PRIVACY_OBS_HIDDEN | DAK_PRIVACY_OBS_USER_INSTALLED,
        "hidden-app");
    assert(dak_hidden_app_detector(&observation, 1u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 1u && report.findings[0].rule_id == 1002u);

    make_observation(&observation, DAK_PRIVACY_OBS_GRANTED, "camera-permission");
    assert(dak_permission_auditor(&observation, 1u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 1u && report.findings[0].rule_id == 1003u);

    make_observation(&observation,
        DAK_PRIVACY_OBS_ENABLED | DAK_PRIVACY_OBS_HIDDEN,
        "startup-entry");
    assert(dak_startup_persistence_scan(&observation, 1u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 1u && report.findings[0].rule_id == 1004u);

    make_observation(&observation, DAK_PRIVACY_OBS_EXTERNAL, "network-peer");
    assert(dak_network_connection_audit(&observation, 1u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 1u && report.findings[0].rule_id == 1005u);

    make_observation(&observation, DAK_PRIVACY_OBS_ACCESS_ACTIVE, "camera");
    assert(dak_camera_access_monitor(&observation, 1u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 1u && report.findings[0].rule_id == 1006u);

    make_observation(&observation,
        DAK_PRIVACY_OBS_ACCESS_ACTIVE | DAK_PRIVACY_OBS_USER_CONSENTED,
        "microphone");
    assert(dak_microphone_access_monitor(&observation, 1u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 1u && report.findings[0].rule_id == 1007u);

    make_observation(&observation, DAK_PRIVACY_OBS_ACCESS_ACTIVE, "location");
    assert(dak_location_access_audit(&observation, 1u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 1u && report.findings[0].rule_id == 1008u);

    make_observation(&observation,
        DAK_PRIVACY_OBS_SECRET_PRESENT | DAK_PRIVACY_OBS_PLAINTEXT,
        "credential-store");
    assert(dak_credential_exposure_check(&observation, 1u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 1u && report.findings[0].rule_id == 1009u);

    assert(dak_event_journal_init(&journal, event_storage, 4u) == DAK_EVENT_JOURNAL_OK);
    assert(dak_unauthorized_access_alert(&report, &journal, 123u) == DAK_PRIVACY_OK);
    assert(journal.count == 1u);
    assert(dak_event_journal_read(&journal, 0u, &stored_event) == DAK_EVENT_JOURNAL_OK);
    assert(stored_event.event.subsystem == DAK_PRIVACY_SUBSYSTEM_ID);
    assert(stored_event.event.code == 1009u);

    make_observation(&observation,
        DAK_PRIVACY_OBS_OS_TRACKER_ALERT | DAK_PRIVACY_OBS_REPEATED,
        "unknown-tracker");
    assert(dak_tracking_device_detector(&observation, 1u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 1u && report.findings[0].rule_id == 1011u);

    memset(&evidence, 0, sizeof evidence);
    evidence.timestamp_ms = 123u;
    evidence.event_type = 1u;
    evidence.severity = DAK_PRIVACY_WARNING;
    (void)strncpy(evidence.actor, "privacy-guard", sizeof evidence.actor - 1u);
    (void)strncpy(evidence.action, "audit-result", sizeof evidence.action - 1u);
    assert(dak_evidence_integrity_guard(
        &evidence, previous_hash, fake_sha256, &hash_calls) == DAK_PRIVACY_OK);
    assert(hash_calls == 1u);
    evidence.record_hash[0] = 1u;
    assert(dak_evidence_integrity_guard(
        &evidence, previous_hash, fake_sha256, &hash_calls) ==
        DAK_PRIVACY_INTEGRITY_FAILURE);
    evidence.record_hash[0] = 0u;
    previous_hash[0] = 1u;
    assert(dak_evidence_integrity_guard(
        &evidence, previous_hash, fake_sha256, &hash_calls) ==
        DAK_PRIVACY_INTEGRITY_FAILURE);

    assert(dak_emergency_privacy_lock(
        DAK_PRIVACY_LOCK_CAMERA, true, false, true,
        apply_privacy_lock, &lock_state) == DAK_PRIVACY_ACTION_DENIED);
    assert(lock_state.calls == 0u);
    assert(dak_emergency_privacy_lock(
        DAK_PRIVACY_LOCK_CAMERA | DAK_PRIVACY_LOCK_MICROPHONE,
        true, true, true, apply_privacy_lock, &lock_state) == DAK_PRIVACY_OK);
    assert(lock_state.calls == 1u);
    assert(lock_state.last_mask ==
        (DAK_PRIVACY_LOCK_CAMERA | DAK_PRIVACY_LOCK_MICROPHONE));
    assert(dak_emergency_privacy_lock(
        UINT32_C(0x80000000), true, true, true,
        apply_privacy_lock, &lock_state) == DAK_PRIVACY_INVALID_ARGUMENT);
    assert(lock_state.calls == 1u);

    assert(dak_hidden_app_detector(NULL, 1u, &report) == DAK_PRIVACY_INVALID_ARGUMENT);
    assert(dak_hidden_app_detector(
        &observation, DAK_PRIVACY_MAX_OBSERVATIONS + 1u, &report) ==
        DAK_PRIVACY_LIMIT_EXCEEDED);
    assert(dak_hidden_app_detector(NULL, 0u, &report) == DAK_PRIVACY_OK);
    assert(report.count == 0u);

    return 0;
}
