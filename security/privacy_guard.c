#include "privacy_guard.h"

#include <string.h>

#define RULE_PROCESS_UNAPPROVED 1001u
#define RULE_APP_HIDDEN 1002u
#define RULE_PERMISSION_UNCONSENTED 1003u
#define RULE_STARTUP_UNAPPROVED 1004u
#define RULE_NETWORK_UNAPPROVED 1005u
#define RULE_CAMERA_UNCONSENTED 1006u
#define RULE_MICROPHONE_UNCONSENTED 1007u
#define RULE_LOCATION_UNCONSENTED 1008u
#define RULE_CREDENTIAL_EXPOSED 1009u
#define RULE_TRACKER_UNKNOWN 1011u

#define EVIDENCE_SERIALIZED_CAPACITY 210u

static size_t text_length(const char *value, size_t capacity) {
    size_t length = 0u;

    if (value == NULL) {
        return capacity;
    }

    while (length < capacity && value[length] != '\0') {
        ++length;
    }
    return length;
}

static int text_valid(const char *value, size_t capacity, int allow_empty) {
    size_t index;
    const size_t length = text_length(value, capacity);

    if (value == NULL || length == capacity || (!allow_empty && length == 0u)) {
        return 0;
    }

    for (index = 0u; index < length; ++index) {
        const unsigned char character = (unsigned char)value[index];
        if (character < 0x20u || character == 0x7fu) {
            return 0;
        }
    }
    return 1;
}

static void copy_text(char *destination, size_t capacity, const char *source) {
    const size_t length = text_length(source, capacity);
    if (length < capacity) {
        memcpy(destination, source, length + 1u);
    }
}

static dak_privacy_status validate_observations(
    const dak_privacy_observation *items,
    size_t count,
    dak_privacy_report *report) {
    size_t index;

    if (report == NULL) {
        return DAK_PRIVACY_INVALID_ARGUMENT;
    }

    report->count = 0u;
    report->dropped_count = 0u;

    if (count > DAK_PRIVACY_MAX_OBSERVATIONS) {
        return DAK_PRIVACY_LIMIT_EXCEEDED;
    }
    if (count != 0u && items == NULL) {
        return DAK_PRIVACY_INVALID_ARGUMENT;
    }

    for (index = 0u; index < count; ++index) {
        if (!text_valid(items[index].subject, sizeof items[index].subject, 0) ||
            !text_valid(items[index].detail, sizeof items[index].detail, 1)) {
            return DAK_PRIVACY_INVALID_ARGUMENT;
        }
    }

    return DAK_PRIVACY_OK;
}

static void add_finding(
    dak_privacy_report *report,
    uint32_t rule_id,
    dak_privacy_severity severity,
    const dak_privacy_observation *item,
    const char *message) {
    dak_privacy_finding *finding;

    if (report->count >= DAK_PRIVACY_MAX_FINDINGS) {
        if (report->dropped_count != SIZE_MAX) {
            ++report->dropped_count;
        }
        return;
    }

    finding = &report->findings[report->count];
    finding->rule_id = rule_id;
    finding->severity = severity;
    copy_text(finding->subject, sizeof finding->subject, item->subject);
    copy_text(finding->detail, sizeof finding->detail, message);
    ++report->count;
}

dak_privacy_status dak_spyware_process_audit(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report) {
    size_t index;
    dak_privacy_status status = validate_observations(items, count, report);

    if (status != DAK_PRIVACY_OK) {
        return status;
    }

    for (index = 0u; index < count; ++index) {
        const uint32_t flags = items[index].flags;
        const int unapproved = (flags & DAK_PRIVACY_OBS_USER_APPROVED) == 0u;
        const int hidden_unapproved =
            (flags & DAK_PRIVACY_OBS_HIDDEN) != 0u && unapproved;
        const int privileged_unsigned =
            (flags & DAK_PRIVACY_OBS_PRIVILEGED) != 0u &&
            (flags & DAK_PRIVACY_OBS_UNSIGNED) != 0u && unapproved;
        const int remote_unapproved =
            (flags & DAK_PRIVACY_OBS_REMOTE_CONTROL) != 0u && unapproved;

        if (hidden_unapproved || privileged_unsigned || remote_unapproved) {
            add_finding(report, RULE_PROCESS_UNAPPROVED, DAK_PRIVACY_CRITICAL,
                        &items[index],
                        "process metadata indicates hidden, privileged, or remote-control activity without approval");
        }
    }

    return DAK_PRIVACY_OK;
}

dak_privacy_status dak_hidden_app_detector(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report) {
    size_t index;
    dak_privacy_status status = validate_observations(items, count, report);

    if (status != DAK_PRIVACY_OK) {
        return status;
    }

    for (index = 0u; index < count; ++index) {
        const uint32_t flags = items[index].flags;
        const int user_app = (flags & DAK_PRIVACY_OBS_USER_INSTALLED) != 0u;
        const int system_app = (flags & DAK_PRIVACY_OBS_SYSTEM_COMPONENT) != 0u;
        const int hidden = (flags & DAK_PRIVACY_OBS_HIDDEN) != 0u;
        const int approved = (flags & DAK_PRIVACY_OBS_USER_APPROVED) != 0u;

        if (hidden && user_app && !system_app && !approved) {
            add_finding(report, RULE_APP_HIDDEN, DAK_PRIVACY_WARNING,
                        &items[index],
                        "user-installed application is marked hidden and has no recorded approval");
        }
    }

    return DAK_PRIVACY_OK;
}

dak_privacy_status dak_permission_auditor(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report) {
    size_t index;
    dak_privacy_status status = validate_observations(items, count, report);

    if (status != DAK_PRIVACY_OK) {
        return status;
    }

    for (index = 0u; index < count; ++index) {
        const uint32_t flags = items[index].flags;
        const int granted = (flags & DAK_PRIVACY_OBS_GRANTED) != 0u;
        const int consented = (flags & DAK_PRIVACY_OBS_USER_CONSENTED) != 0u;
        const int active_without_indicator =
            (flags & DAK_PRIVACY_OBS_ACCESS_ACTIVE) != 0u &&
            (flags & DAK_PRIVACY_OBS_VISIBLE_INDICATOR) == 0u;

        if ((granted && !consented) || active_without_indicator) {
            add_finding(report, RULE_PERMISSION_UNCONSENTED, DAK_PRIVACY_WARNING,
                        &items[index],
                        "sensitive permission is granted without consent or active access lacks a visible indicator");
        }
    }

    return DAK_PRIVACY_OK;
}

dak_privacy_status dak_startup_persistence_scan(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report) {
    size_t index;
    dak_privacy_status status = validate_observations(items, count, report);

    if (status != DAK_PRIVACY_OK) {
        return status;
    }

    for (index = 0u; index < count; ++index) {
        const uint32_t flags = items[index].flags;
        const int enabled = (flags & DAK_PRIVACY_OBS_ENABLED) != 0u;
        const int approved = (flags & DAK_PRIVACY_OBS_USER_APPROVED) != 0u;
        const int questionable =
            (flags & DAK_PRIVACY_OBS_HIDDEN) != 0u ||
            (flags & DAK_PRIVACY_OBS_UNSIGNED) != 0u ||
            (flags & DAK_PRIVACY_OBS_TRUSTED) == 0u;

        if (enabled && !approved && questionable) {
            add_finding(report, RULE_STARTUP_UNAPPROVED, DAK_PRIVACY_WARNING,
                        &items[index],
                        "enabled startup entry is hidden, unsigned, or untrusted and has no approval");
        }
    }

    return DAK_PRIVACY_OK;
}

dak_privacy_status dak_network_connection_audit(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report) {
    size_t index;
    dak_privacy_status status = validate_observations(items, count, report);

    if (status != DAK_PRIVACY_OK) {
        return status;
    }

    for (index = 0u; index < count; ++index) {
        const uint32_t flags = items[index].flags;
        const int external = (flags & DAK_PRIVACY_OBS_EXTERNAL) != 0u;
        const int approved = (flags & DAK_PRIVACY_OBS_USER_APPROVED) != 0u;

        if (external && !approved) {
            add_finding(report, RULE_NETWORK_UNAPPROVED, DAK_PRIVACY_WARNING,
                        &items[index],
                        "connection metadata identifies an external endpoint outside the approved policy set");
        }
    }

    return DAK_PRIVACY_OK;
}

static dak_privacy_status audit_sensor_access(
    const dak_privacy_observation *items,
    size_t count,
    dak_privacy_report *report,
    uint32_t rule_id,
    const char *message,
    int require_visible_indicator) {
    size_t index;
    dak_privacy_status status = validate_observations(items, count, report);

    if (status != DAK_PRIVACY_OK) {
        return status;
    }

    for (index = 0u; index < count; ++index) {
        const uint32_t flags = items[index].flags;
        const int active = (flags & DAK_PRIVACY_OBS_ACCESS_ACTIVE) != 0u;
        const int consented = (flags & DAK_PRIVACY_OBS_USER_CONSENTED) != 0u;
        const int visible = (flags & DAK_PRIVACY_OBS_VISIBLE_INDICATOR) != 0u;

        if (active && (!consented || (require_visible_indicator && !visible))) {
            add_finding(report, rule_id, DAK_PRIVACY_CRITICAL, &items[index], message);
        }
    }

    return DAK_PRIVACY_OK;
}

dak_privacy_status dak_camera_access_monitor(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report) {
    return audit_sensor_access(
        items, count, report, RULE_CAMERA_UNCONSENTED,
        "camera access is active without recorded consent or a visible indicator", 1);
}

dak_privacy_status dak_microphone_access_monitor(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report) {
    return audit_sensor_access(
        items, count, report, RULE_MICROPHONE_UNCONSENTED,
        "microphone access is active without recorded consent or a visible indicator", 1);
}

dak_privacy_status dak_location_access_audit(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report) {
    return audit_sensor_access(
        items, count, report, RULE_LOCATION_UNCONSENTED,
        "location access is active without recorded consent", 0);
}

dak_privacy_status dak_credential_exposure_check(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report) {
    size_t index;
    dak_privacy_status status = validate_observations(items, count, report);

    if (status != DAK_PRIVACY_OK) {
        return status;
    }

    for (index = 0u; index < count; ++index) {
        const uint32_t flags = items[index].flags;
        const int secret = (flags & DAK_PRIVACY_OBS_SECRET_PRESENT) != 0u;
        const int plaintext = (flags & DAK_PRIVACY_OBS_PLAINTEXT) != 0u;
        const int world_readable = (flags & DAK_PRIVACY_OBS_WORLD_READABLE) != 0u;
        const int unapproved_sync =
            (flags & DAK_PRIVACY_OBS_CLOUD_SYNCED) != 0u &&
            (flags & DAK_PRIVACY_OBS_USER_APPROVED) == 0u;

        if (secret && (plaintext || world_readable || unapproved_sync)) {
            add_finding(report, RULE_CREDENTIAL_EXPOSED, DAK_PRIVACY_CRITICAL,
                        &items[index],
                        "credential metadata indicates plaintext storage, broad read access, or unapproved synchronization");
        }
    }

    return DAK_PRIVACY_OK;
}

dak_privacy_status dak_unauthorized_access_alert(
    const dak_privacy_report *report,
    dak_event_journal *journal,
    uint64_t monotonic_ticks) {
    size_t index;

    if (report == NULL || journal == NULL || report->count > DAK_PRIVACY_MAX_FINDINGS) {
        return DAK_PRIVACY_INVALID_ARGUMENT;
    }

    for (index = 0u; index < report->count; ++index) {
        const dak_privacy_finding *finding = &report->findings[index];
        dak_event_input event;

        if (finding->rule_id == 0u || finding->rule_id > UINT16_MAX ||
            (finding->severity != DAK_PRIVACY_INFO &&
             finding->severity != DAK_PRIVACY_WARNING &&
             finding->severity != DAK_PRIVACY_CRITICAL) ||
            !text_valid(finding->subject, sizeof finding->subject, 0)) {
            return DAK_PRIVACY_INVALID_ARGUMENT;
        }

        memset(&event, 0, sizeof event);
        event.monotonic_ticks = monotonic_ticks;
        event.subsystem = DAK_PRIVACY_SUBSYSTEM_ID;
        event.code = (uint16_t)finding->rule_id;
        event.severity = (uint8_t)(finding->severity == DAK_PRIVACY_CRITICAL
            ? DAK_EVENT_CRITICAL
            : DAK_EVENT_WARNING);
        memcpy(event.message, "privacy audit finding", sizeof "privacy audit finding");

        if (dak_event_journal_append(journal, &event, NULL) != DAK_EVENT_JOURNAL_OK) {
            return DAK_PRIVACY_EVENT_JOURNAL_FAILED;
        }
    }

    return DAK_PRIVACY_OK;
}

dak_privacy_status dak_tracking_device_detector(
    const dak_privacy_observation *items, size_t count, dak_privacy_report *report) {
    size_t index;
    dak_privacy_status status = validate_observations(items, count, report);

    if (status != DAK_PRIVACY_OK) {
        return status;
    }

    for (index = 0u; index < count; ++index) {
        const uint32_t flags = items[index].flags;
        const int reported_by_os = (flags & DAK_PRIVACY_OBS_OS_TRACKER_ALERT) != 0u;
        const int repeated = (flags & DAK_PRIVACY_OBS_REPEATED) != 0u;
        const int owner_known = (flags & DAK_PRIVACY_OBS_OWNER_KNOWN) != 0u;
        const int dismissed = (flags & DAK_PRIVACY_OBS_USER_DISMISSED) != 0u;

        if (reported_by_os && repeated && !owner_known && !dismissed) {
            add_finding(report, RULE_TRACKER_UNKNOWN, DAK_PRIVACY_WARNING,
                        &items[index],
                        "the operating system repeatedly reported an unknown nearby tracker");
        }
    }

    return DAK_PRIVACY_OK;
}

static void append_u16(uint8_t *buffer, size_t *offset, uint16_t value) {
    buffer[*offset] = (uint8_t)(value >> 8u);
    buffer[*offset + 1u] = (uint8_t)value;
    *offset += 2u;
}

static void append_u32(uint8_t *buffer, size_t *offset, uint32_t value) {
    buffer[*offset] = (uint8_t)(value >> 24u);
    buffer[*offset + 1u] = (uint8_t)(value >> 16u);
    buffer[*offset + 2u] = (uint8_t)(value >> 8u);
    buffer[*offset + 3u] = (uint8_t)value;
    *offset += 4u;
}

static void append_u64(uint8_t *buffer, size_t *offset, uint64_t value) {
    unsigned int shift;

    for (shift = 56u; ; shift -= 8u) {
        buffer[*offset] = (uint8_t)(value >> shift);
        ++(*offset);
        if (shift == 0u) {
            break;
        }
    }
}

dak_privacy_status dak_evidence_integrity_guard(
    const dak_privacy_evidence_record *record,
    const uint8_t expected_previous_hash[DAK_PRIVACY_HASH_SIZE],
    dak_privacy_sha256_fn sha256,
    void *context) {
    uint8_t serialized[EVIDENCE_SERIALIZED_CAPACITY];
    uint8_t calculated_hash[DAK_PRIVACY_HASH_SIZE];
    size_t offset = 0u;
    const size_t actor_length = text_length(
        record == NULL ? NULL : record->actor,
        record == NULL ? 0u : sizeof record->actor);
    const size_t action_length = text_length(
        record == NULL ? NULL : record->action,
        record == NULL ? 0u : sizeof record->action);

    if (record == NULL || expected_previous_hash == NULL || sha256 == NULL ||
        record->timestamp_ms == 0u || record->event_type == 0u ||
        record->severity < DAK_PRIVACY_INFO ||
        record->severity > DAK_PRIVACY_CRITICAL ||
        !text_valid(record->actor, sizeof record->actor, 0) ||
        !text_valid(record->action, sizeof record->action, 0)) {
        return DAK_PRIVACY_INVALID_ARGUMENT;
    }

    if (memcmp(record->previous_hash, expected_previous_hash, DAK_PRIVACY_HASH_SIZE) != 0) {
        return DAK_PRIVACY_INTEGRITY_FAILURE;
    }

    append_u64(serialized, &offset, record->timestamp_ms);
    append_u32(serialized, &offset, record->event_type);
    append_u32(serialized, &offset, record->severity);
    append_u16(serialized, &offset, (uint16_t)actor_length);
    memcpy(serialized + offset, record->actor, actor_length);
    offset += actor_length;
    append_u16(serialized, &offset, (uint16_t)action_length);
    memcpy(serialized + offset, record->action, action_length);
    offset += action_length;
    memcpy(serialized + offset, record->previous_hash, DAK_PRIVACY_HASH_SIZE);
    offset += DAK_PRIVACY_HASH_SIZE;

    if (offset > sizeof serialized || sha256(serialized, offset, calculated_hash, context) != 1) {
        return DAK_PRIVACY_CALLBACK_FAILED;
    }
    if (memcmp(record->record_hash, calculated_hash, DAK_PRIVACY_HASH_SIZE) != 0) {
        return DAK_PRIVACY_INTEGRITY_FAILURE;
    }

    return DAK_PRIVACY_OK;
}

dak_privacy_status dak_emergency_privacy_lock(
    uint32_t resource_mask,
    bool owner_confirmed,
    bool interactive_confirmation,
    bool visible_feedback_enabled,
    dak_privacy_lock_apply_fn apply,
    void *context) {
    if (resource_mask == 0u || (resource_mask & ~DAK_PRIVACY_LOCK_ALL) != 0u || apply == NULL) {
        return DAK_PRIVACY_INVALID_ARGUMENT;
    }
    if (!owner_confirmed || !interactive_confirmation || !visible_feedback_enabled) {
        return DAK_PRIVACY_ACTION_DENIED;
    }
    if (apply(resource_mask, context) != 1) {
        return DAK_PRIVACY_CALLBACK_FAILED;
    }

    return DAK_PRIVACY_OK;
}

const char *dak_privacy_status_name(dak_privacy_status status) {
    switch (status) {
        case DAK_PRIVACY_OK: return "ok";
        case DAK_PRIVACY_INVALID_ARGUMENT: return "invalid argument";
        case DAK_PRIVACY_LIMIT_EXCEEDED: return "limit exceeded";
        case DAK_PRIVACY_ACTION_DENIED: return "action denied";
        case DAK_PRIVACY_INTEGRITY_FAILURE: return "integrity failure";
        case DAK_PRIVACY_CALLBACK_FAILED: return "callback failed";
        case DAK_PRIVACY_EVENT_JOURNAL_FAILED: return "event journal failed";
        default: return "unknown privacy status";
    }
}
