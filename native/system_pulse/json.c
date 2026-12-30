#include "dak/system/pulse.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct dak_pulse_json_writer {
    char *buffer;
    size_t capacity;
    size_t length;
} dak_pulse_json_writer;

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
    if (snapshot->health > (uint32_t)DAK_SYSTEM_PULSE_BLOCKED ||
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

static bool append_char(dak_pulse_json_writer *writer, char value)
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

static bool append_text(dak_pulse_json_writer *writer, const char *value)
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

static bool append_u64(dak_pulse_json_writer *writer, uint64_t value)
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

static bool append_field(
    dak_pulse_json_writer *writer,
    const char *name,
    uint64_t value,
    bool comma
)
{
    return (!comma || append_char(writer, ',')) &&
        append_char(writer, '"') && append_text(writer, name) &&
        append_text(writer, "\":") && append_u64(writer, value);
}

static bool write_document(
    dak_pulse_json_writer *writer,
    const dak_system_pulse_snapshot_v1 *snapshot
)
{
    return append_text(writer,
        "{\"schema\":\"dak.system-pulse.snapshot.v1\",\"abi_version\":") &&
        append_u64(writer, (uint64_t)snapshot->version) &&
        append_text(writer, ",\"observed_ticks\":") &&
        append_u64(writer, snapshot->observed_ticks) &&
        append_text(writer, ",\"health\":\"") &&
        append_text(writer, dak_system_pulse_health_name(snapshot->health)) &&
        append_text(writer, "\",\"flags\":") &&
        append_u64(writer, (uint64_t)snapshot->flags) &&
        append_text(writer, ",\"services\":{") &&
        append_field(writer, "seen", snapshot->services_seen, false) &&
        append_field(writer, "online", snapshot->services_online, true) &&
        append_field(writer, "transitioning", snapshot->services_transitioning, true) &&
        append_field(writer, "stopped", snapshot->services_stopped, true) &&
        append_field(writer, "failed", snapshot->services_failed, true) &&
        append_field(writer, "quarantined", snapshot->services_quarantined, true) &&
        append_field(writer, "stale", snapshot->services_stale, true) &&
        append_field(writer, "required_unavailable",
            snapshot->required_services_unavailable, true) &&
        append_text(writer, "},\"layers\":{") &&
        append_field(writer, "seen", snapshot->layers_seen, false) &&
        append_field(writer, "integrated", snapshot->layers_integrated, true) &&
        append_field(writer, "target_tested", snapshot->layers_target_tested, true) &&
        append_field(writer, "hardware_qualified",
            snapshot->layers_hardware_qualified, true) &&
        append_field(writer, "required_unintegrated",
            snapshot->required_layers_unintegrated, true) &&
        append_text(writer, "}}");
}

dak_system_pulse_status dak_system_pulse_write_json(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *buffer,
    size_t buffer_capacity,
    size_t *required_capacity
) {
    dak_pulse_json_writer measure = {NULL, 0u, 0u};
    dak_pulse_json_writer output;
    dak_system_pulse_status status;

    if (required_capacity == NULL ||
        (buffer == NULL && buffer_capacity != 0u)) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }

    status = validate_snapshot(snapshot);
    if (status != DAK_SYSTEM_PULSE_OK) {
        return status;
    }
    if (!write_document(&measure, snapshot) || measure.length == SIZE_MAX) {
        return DAK_SYSTEM_PULSE_INVALID_SNAPSHOT;
    }

    *required_capacity = measure.length + 1u;
    if (buffer == NULL) {
        return DAK_SYSTEM_PULSE_OK;
    }
    if (buffer_capacity < *required_capacity) {
        return DAK_SYSTEM_PULSE_OUTPUT_TOO_SMALL;
    }

    output.buffer = buffer;
    output.capacity = buffer_capacity - 1u;
    output.length = 0u;
    if (!write_document(&output, snapshot) || output.length != measure.length) {
        buffer[0] = '\0';
        return DAK_SYSTEM_PULSE_INVALID_SNAPSHOT;
    }
    buffer[output.length] = '\0';
    return DAK_SYSTEM_PULSE_OK;
}
