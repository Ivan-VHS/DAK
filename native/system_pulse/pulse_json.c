#include "dak/system/pulse_json.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static const char *pulse_health_name(uint32_t health) {
    switch ((dak_system_pulse_health)health) {
    case DAK_SYSTEM_PULSE_HEALTHY:
        return "healthy";
    case DAK_SYSTEM_PULSE_DEGRADED:
        return "degraded";
    case DAK_SYSTEM_PULSE_BLOCKED:
        return "blocked";
    default:
        return "unknown";
    }
}

dak_system_pulse_json_status dak_system_pulse_json_format(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *output,
    size_t output_capacity,
    size_t *required_size
) {
    char staged[DAK_SYSTEM_PULSE_JSON_MAX_BYTES];
    int formatted;
    size_t needed;

    if (snapshot == NULL || output == NULL || output_capacity == 0u ||
        required_size == NULL) {
        return DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT;
    }
    if (snapshot->struct_size != (uint32_t)sizeof(*snapshot) ||
        snapshot->version != DAK_SYSTEM_PULSE_ABI_VERSION ||
        snapshot->health > (uint32_t)DAK_SYSTEM_PULSE_BLOCKED) {
        return DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT;
    }

    formatted = snprintf(
        staged,
        sizeof(staged),
        "{\n"
        "  \"schema\": \"dak.system-pulse.v1\",\n"
        "  \"health\": \"%s\",\n"
        "  \"flags\": %" PRIu32 ",\n"
        "  \"observed_ticks\": %" PRIu64 ",\n"
        "  \"services\": {\n"
        "    \"seen\": %" PRIu32 ",\n"
        "    \"online\": %" PRIu32 ",\n"
        "    \"transitioning\": %" PRIu32 ",\n"
        "    \"stopped\": %" PRIu32 ",\n"
        "    \"failed\": %" PRIu32 ",\n"
        "    \"quarantined\": %" PRIu32 ",\n"
        "    \"stale\": %" PRIu32 ",\n"
        "    \"required_unavailable\": %" PRIu32 "\n"
        "  },\n"
        "  \"layers\": {\n"
        "    \"seen\": %" PRIu32 ",\n"
        "    \"integrated\": %" PRIu32 ",\n"
        "    \"target_tested\": %" PRIu32 ",\n"
        "    \"hardware_qualified\": %" PRIu32 ",\n"
        "    \"required_unintegrated\": %" PRIu32 "\n"
        "  }\n"
        "}\n",
        pulse_health_name(snapshot->health),
        snapshot->flags,
        snapshot->observed_ticks,
        snapshot->services_seen,
        snapshot->services_online,
        snapshot->services_transitioning,
        snapshot->services_stopped,
        snapshot->services_failed,
        snapshot->services_quarantined,
        snapshot->services_stale,
        snapshot->required_services_unavailable,
        snapshot->layers_seen,
        snapshot->layers_integrated,
        snapshot->layers_target_tested,
        snapshot->layers_hardware_qualified,
        snapshot->required_layers_unintegrated
    );

    if (formatted < 0 || (size_t)formatted >= sizeof(staged)) {
        return DAK_SYSTEM_PULSE_JSON_FORMAT_ERROR;
    }

    needed = (size_t)formatted + 1u;
    *required_size = needed;
    if (output_capacity < needed) {
        return DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL;
    }

    (void)memcpy(output, staged, needed);
    return DAK_SYSTEM_PULSE_JSON_OK;
}

const char *dak_system_pulse_json_status_name(
    dak_system_pulse_json_status status
) {
    switch (status) {
    case DAK_SYSTEM_PULSE_JSON_OK:
        return "ok";
    case DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT:
        return "invalid-argument";
    case DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT:
        return "invalid-snapshot";
    case DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL:
        return "buffer-too-small";
    case DAK_SYSTEM_PULSE_JSON_FORMAT_ERROR:
        return "format-error";
    default:
        return "unknown";
    }
}
