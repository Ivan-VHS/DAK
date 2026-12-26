#include "dak/system/pulse.h"

#include <stdio.h>
#include <string.h>

static dak_system_pulse_status validate_snapshot(
    const dak_system_pulse_snapshot_v1 *snapshot
) {
    uint64_t service_states;

    if (snapshot == NULL) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }
    if (snapshot->struct_size != (uint32_t)sizeof(*snapshot) ||
        snapshot->version != DAK_SYSTEM_PULSE_ABI_VERSION) {
        return DAK_SYSTEM_PULSE_INVALID_VERSION;
    }
    if (snapshot->health > (uint32_t)DAK_SYSTEM_PULSE_HEALTH_BLOCKED ||
        (snapshot->flags & ~DAK_SYSTEM_PULSE_FLAGS_KNOWN_MASK) != 0u ||
        snapshot->services_seen > DAK_SYSTEM_PULSE_MAX_SERVICES ||
        snapshot->layers_seen > DAK_SYSTEM_PULSE_MAX_LAYERS) {
        return DAK_SYSTEM_PULSE_INVALID_SNAPSHOT;
    }

    service_states = (uint64_t)snapshot->services_online +
        (uint64_t)snapshot->services_transitioning +
        (uint64_t)snapshot->services_stopped +
        (uint64_t)snapshot->services_failed +
        (uint64_t)snapshot->services_quarantined;
    if (service_states != (uint64_t)snapshot->services_seen ||
        snapshot->services_stale > snapshot->services_seen ||
        snapshot->required_services_unavailable > snapshot->services_seen) {
        return DAK_SYSTEM_PULSE_INVALID_SNAPSHOT;
    }

    if (snapshot->layers_integrated > snapshot->layers_seen ||
        snapshot->layers_target_tested > snapshot->layers_seen ||
        snapshot->layers_hardware_qualified > snapshot->layers_seen ||
        snapshot->required_layers_unintegrated > snapshot->layers_seen) {
        return DAK_SYSTEM_PULSE_INVALID_SNAPSHOT;
    }

    return DAK_SYSTEM_PULSE_OK;
}

static int format_snapshot_json(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *buffer,
    size_t capacity
) {
    return snprintf(
        buffer,
        capacity,
        "{\"schema\":\"dak.system-pulse.snapshot.v1\","
        "\"abi_version\":%u,"
        "\"observed_ticks\":%llu,"
        "\"health\":\"%s\","
        "\"flags\":%u,"
        "\"services\":{"
            "\"seen\":%u,"
            "\"online\":%u,"
            "\"transitioning\":%u,"
            "\"stopped\":%u,"
            "\"failed\":%u,"
            "\"quarantined\":%u,"
            "\"stale\":%u,"
            "\"required_unavailable\":%u"
        "},"
        "\"layers\":{"
            "\"seen\":%u,"
            "\"integrated\":%u,"
            "\"target_tested\":%u,"
            "\"hardware_qualified\":%u,"
            "\"required_unintegrated\":%u"
        "}}",
        (unsigned int)snapshot->version,
        (unsigned long long)snapshot->observed_ticks,
        dak_system_pulse_health_name(snapshot->health),
        (unsigned int)snapshot->flags,
        (unsigned int)snapshot->services_seen,
        (unsigned int)snapshot->services_online,
        (unsigned int)snapshot->services_transitioning,
        (unsigned int)snapshot->services_stopped,
        (unsigned int)snapshot->services_failed,
        (unsigned int)snapshot->services_quarantined,
        (unsigned int)snapshot->services_stale,
        (unsigned int)snapshot->required_services_unavailable,
        (unsigned int)snapshot->layers_seen,
        (unsigned int)snapshot->layers_integrated,
        (unsigned int)snapshot->layers_target_tested,
        (unsigned int)snapshot->layers_hardware_qualified,
        (unsigned int)snapshot->required_layers_unintegrated
    );
}

dak_system_pulse_status dak_system_pulse_write_json(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *buffer,
    size_t buffer_capacity,
    size_t *required_capacity
) {
    dak_system_pulse_status status;
    char encoded[512];
    int formatted_length;
    size_t required;

    if (required_capacity == NULL || (buffer == NULL && buffer_capacity != 0u)) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }

    status = validate_snapshot(snapshot);
    if (status != DAK_SYSTEM_PULSE_OK) {
        return status;
    }

    formatted_length = format_snapshot_json(snapshot, encoded, sizeof(encoded));
    if (formatted_length < 0 || (size_t)formatted_length >= sizeof(encoded)) {
        return DAK_SYSTEM_PULSE_INVALID_SNAPSHOT;
    }

    required = (size_t)formatted_length + 1u;
    *required_capacity = required;

    if (buffer == NULL) {
        return DAK_SYSTEM_PULSE_OK;
    }
    if (buffer_capacity < required) {
        return DAK_SYSTEM_PULSE_OUTPUT_TOO_SMALL;
    }

    (void)memcpy(buffer, encoded, required);

    return DAK_SYSTEM_PULSE_OK;
}
