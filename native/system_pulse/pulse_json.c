#include "dak/system/pulse_json.h"

#include <stdbool.h>
#include <stdint.h>

#define DAK_PULSE_KNOWN_FLAGS ( \
    DAK_SYSTEM_PULSE_FLAG_NO_SERVICE_DATA | \
    DAK_SYSTEM_PULSE_FLAG_REQUIRED_SERVICE_UNAVAILABLE | \
    DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE | \
    DAK_SYSTEM_PULSE_FLAG_STALE_SERVICE | \
    DAK_SYSTEM_PULSE_FLAG_REQUIRED_LAYER_UNINTEGRATED | \
    DAK_SYSTEM_PULSE_FLAG_LAYER_NOT_TARGET_TESTED | \
    DAK_SYSTEM_PULSE_FLAG_HARDWARE_NOT_QUALIFIED | \
    DAK_SYSTEM_PULSE_FLAG_NO_LAYER_DATA)

typedef struct dak_json_writer {
    char *buffer;
    size_t capacity;
    size_t length;
} dak_json_writer;

static bool snapshot_is_valid(const dak_system_pulse_snapshot_v1 *snapshot)
{
    uint32_t service_state_total;

    if (snapshot == NULL ||
        snapshot->struct_size != (uint32_t)sizeof(*snapshot) ||
        snapshot->version != DAK_SYSTEM_PULSE_ABI_VERSION ||
        snapshot->health > (uint32_t)DAK_SYSTEM_PULSE_BLOCKED ||
        (snapshot->flags & ~(uint32_t)DAK_PULSE_KNOWN_FLAGS) != 0u) {
        return false;
    }

    if (snapshot->services_seen > DAK_SYSTEM_PULSE_MAX_SERVICES ||
        snapshot->services_online > snapshot->services_seen ||
        snapshot->services_transitioning > snapshot->services_seen ||
        snapshot->services_stopped > snapshot->services_seen ||
        snapshot->services_failed > snapshot->services_seen ||
        snapshot->services_quarantined > snapshot->services_seen ||
        snapshot->services_stale > snapshot->services_seen ||
        snapshot->required_services_unavailable > snapshot->services_seen) {
        return false;
    }

    service_state_total = snapshot->services_online +
        snapshot->services_transitioning + snapshot->services_stopped +
        snapshot->services_failed + snapshot->services_quarantined;
    if (service_state_total != snapshot->services_seen) {
        return false;
    }

    if (snapshot->layers_seen > DAK_SYSTEM_PULSE_MAX_LAYERS ||
        snapshot->layers_integrated > snapshot->layers_seen ||
        snapshot->layers_target_tested > snapshot->layers_seen ||
        snapshot->layers_hardware_qualified > snapshot->layers_seen ||
        snapshot->required_layers_unintegrated > snapshot->layers_seen) {
        return false;
    }

    return true;
}

static bool append_char(dak_json_writer *writer, char value)
{
    if (writer->length == SIZE_MAX) {
        return false;
    }
    if (writer->buffer != NULL) {
        if (writer->length >= writer->capacity) {
            return false;
        }
        writer->buffer[writer->length] = value;
    }
    ++writer->length;
    return true;
}

static bool append_text(dak_json_writer *writer, const char *value)
{
    size_t index = 0u;

    while (value[index] != '\0') {
        if (!append_char(writer, value[index])) {
            return false;
        }
        ++index;
    }
    return true;
}

static bool append_u64(dak_json_writer *writer, uint64_t value)
{
    char digits[20];
    size_t count = 0u;

    do {
        digits[count] = (char)('0' + (char)(value % UINT64_C(10)));
        ++count;
        value /= UINT64_C(10);
    } while (value != 0u);

    while (count > 0u) {
        --count;
        if (!append_char(writer, digits[count])) {
            return false;
        }
    }
    return true;
}

static bool append_named_u32(
    dak_json_writer *writer,
    const char *name,
    uint32_t value,
    bool comma
)
{
    return (!comma || append_char(writer, ',')) &&
        append_char(writer, '"') && append_text(writer, name) &&
        append_text(writer, "\":") && append_u64(writer, (uint64_t)value);
}

static bool write_document(
    dak_json_writer *writer,
    const dak_system_pulse_snapshot_v1 *snapshot
)
{
    return append_text(writer, "{\"schema\":\"dak.system-pulse.v1\",\"version\":") &&
        append_u64(writer, DAK_SYSTEM_PULSE_JSON_VERSION) &&
        append_text(writer, ",\"health\":\"") &&
        append_text(writer, dak_system_pulse_health_name(snapshot->health)) &&
        append_text(writer, "\",\"flags\":") &&
        append_u64(writer, (uint64_t)snapshot->flags) &&
        append_text(writer, ",\"observed_ticks\":") &&
        append_u64(writer, snapshot->observed_ticks) &&
        append_text(writer, ",\"services\":{") &&
        append_named_u32(writer, "seen", snapshot->services_seen, false) &&
        append_named_u32(writer, "online", snapshot->services_online, true) &&
        append_named_u32(writer, "transitioning", snapshot->services_transitioning, true) &&
        append_named_u32(writer, "stopped", snapshot->services_stopped, true) &&
        append_named_u32(writer, "failed", snapshot->services_failed, true) &&
        append_named_u32(writer, "quarantined", snapshot->services_quarantined, true) &&
        append_named_u32(writer, "stale", snapshot->services_stale, true) &&
        append_named_u32(writer, "required_unavailable",
            snapshot->required_services_unavailable, true) &&
        append_text(writer, "},\"layers\":{") &&
        append_named_u32(writer, "seen", snapshot->layers_seen, false) &&
        append_named_u32(writer, "integrated", snapshot->layers_integrated, true) &&
        append_named_u32(writer, "target_tested", snapshot->layers_target_tested, true) &&
        append_named_u32(writer, "hardware_qualified", snapshot->layers_hardware_qualified, true) &&
        append_named_u32(writer, "required_unintegrated",
            snapshot->required_layers_unintegrated, true) &&
        append_text(writer, "}}");
}

dak_system_pulse_json_status dak_system_pulse_json_encode_v1(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *buffer,
    size_t capacity,
    size_t *required_capacity
)
{
    dak_json_writer measure = {NULL, 0u, 0u};
    dak_json_writer output;

    if (required_capacity == NULL || (buffer == NULL && capacity != 0u)) {
        return DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT;
    }
    *required_capacity = 0u;

    if (!snapshot_is_valid(snapshot)) {
        return DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT;
    }
    if (!write_document(&measure, snapshot) || measure.length == SIZE_MAX) {
        return DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT;
    }

    *required_capacity = measure.length + 1u;
    if (buffer == NULL || capacity < *required_capacity) {
        return DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL;
    }

    output.buffer = buffer;
    output.capacity = capacity - 1u;
    output.length = 0u;
    if (!write_document(&output, snapshot) || output.length != measure.length) {
        buffer[0] = '\0';
        return DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT;
    }
    buffer[output.length] = '\0';
    return DAK_SYSTEM_PULSE_JSON_OK;
}

const char *dak_system_pulse_json_status_name(
    dak_system_pulse_json_status status
)
{
    switch (status) {
    case DAK_SYSTEM_PULSE_JSON_OK: return "ok";
    case DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT: return "invalid-snapshot";
    case DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL: return "buffer-too-small";
    default: return "unknown";
    }
}
