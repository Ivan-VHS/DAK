#include "dak/system/pulse_json.h"

#include <string.h>

typedef struct pulse_json_writer {
    char data[DAK_SYSTEM_PULSE_JSON_MAX_BYTES];
    size_t length;
} pulse_json_writer;

static int append_bytes(
    pulse_json_writer *writer,
    const char *value,
    size_t length
)
{
    if (writer == NULL || value == NULL ||
        length >= sizeof(writer->data) - writer->length) {
        return 0;
    }

    (void)memcpy(&writer->data[writer->length], value, length);
    writer->length += length;
    writer->data[writer->length] = '\0';
    return 1;
}

static int append_literal(pulse_json_writer *writer, const char *value)
{
    size_t length = 0u;

    while (value[length] != '\0') {
        ++length;
    }
    return append_bytes(writer, value, length);
}

static int append_u32(pulse_json_writer *writer, uint32_t value)
{
    char digits[10];
    size_t count = 0u;

    do {
        digits[count] = (char)('0' + (value % 10u));
        value /= 10u;
        ++count;
    } while (value != 0u && count < sizeof(digits));

    while (count > 0u) {
        --count;
        if (!append_bytes(writer, &digits[count], 1u)) {
            return 0;
        }
    }
    return 1;
}

static int append_u64(pulse_json_writer *writer, uint64_t value)
{
    char digits[20];
    size_t count = 0u;

    do {
        digits[count] = (char)('0' + (value % UINT64_C(10)));
        value /= UINT64_C(10);
        ++count;
    } while (value != 0u && count < sizeof(digits));

    while (count > 0u) {
        --count;
        if (!append_bytes(writer, &digits[count], 1u)) {
            return 0;
        }
    }
    return 1;
}

static int snapshot_is_valid(const dak_system_pulse_snapshot_v1 *snapshot)
{
    uint64_t classified_services;

    if (snapshot == NULL ||
        snapshot->struct_size != (uint32_t)sizeof(*snapshot) ||
        snapshot->version != DAK_SYSTEM_PULSE_ABI_VERSION ||
        snapshot->health > (uint32_t)DAK_SYSTEM_PULSE_BLOCKED) {
        return 0;
    }

    classified_services =
        (uint64_t)snapshot->services_online +
        (uint64_t)snapshot->services_transitioning +
        (uint64_t)snapshot->services_stopped +
        (uint64_t)snapshot->services_failed +
        (uint64_t)snapshot->services_quarantined;

    if (classified_services != (uint64_t)snapshot->services_seen ||
        snapshot->services_stale > snapshot->services_seen ||
        snapshot->required_services_unavailable > snapshot->services_seen) {
        return 0;
    }

    if (snapshot->layers_integrated > snapshot->layers_seen ||
        snapshot->layers_target_tested > snapshot->layers_seen ||
        snapshot->layers_hardware_qualified > snapshot->layers_seen ||
        snapshot->required_layers_unintegrated > snapshot->layers_seen) {
        return 0;
    }

    return 1;
}

static int encode_snapshot(
    const dak_system_pulse_snapshot_v1 *snapshot,
    pulse_json_writer *writer
)
{
    if (!append_literal(writer, "{\"schema\":\"" DAK_SYSTEM_PULSE_JSON_SCHEMA
        "\",\"version\":1,\"observed_ticks\":") ||
        !append_u64(writer, snapshot->observed_ticks) ||
        !append_literal(writer, ",\"health\":\"") ||
        !append_literal(writer, dak_system_pulse_health_name(snapshot->health)) ||
        !append_literal(writer, "\",\"flags\":") ||
        !append_u32(writer, snapshot->flags) ||
        !append_literal(writer, ",\"services\":{\"seen\":") ||
        !append_u32(writer, snapshot->services_seen) ||
        !append_literal(writer, ",\"online\":") ||
        !append_u32(writer, snapshot->services_online) ||
        !append_literal(writer, ",\"transitioning\":") ||
        !append_u32(writer, snapshot->services_transitioning) ||
        !append_literal(writer, ",\"stopped\":") ||
        !append_u32(writer, snapshot->services_stopped) ||
        !append_literal(writer, ",\"failed\":") ||
        !append_u32(writer, snapshot->services_failed) ||
        !append_literal(writer, ",\"quarantined\":") ||
        !append_u32(writer, snapshot->services_quarantined) ||
        !append_literal(writer, ",\"stale\":") ||
        !append_u32(writer, snapshot->services_stale) ||
        !append_literal(writer, ",\"required_unavailable\":") ||
        !append_u32(writer, snapshot->required_services_unavailable) ||
        !append_literal(writer, "},\"layers\":{\"seen\":") ||
        !append_u32(writer, snapshot->layers_seen) ||
        !append_literal(writer, ",\"integrated\":") ||
        !append_u32(writer, snapshot->layers_integrated) ||
        !append_literal(writer, ",\"target_tested\":") ||
        !append_u32(writer, snapshot->layers_target_tested) ||
        !append_literal(writer, ",\"hardware_qualified\":") ||
        !append_u32(writer, snapshot->layers_hardware_qualified) ||
        !append_literal(writer, ",\"required_unintegrated\":") ||
        !append_u32(writer, snapshot->required_layers_unintegrated) ||
        !append_literal(writer, "}}")) {
        return 0;
    }

    return 1;
}

dak_system_pulse_json_status dak_system_pulse_json_encode(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *buffer,
    size_t capacity,
    size_t *written
)
{
    pulse_json_writer writer = {{0}, 0u};

    if (snapshot == NULL || buffer == NULL || capacity == 0u || written == NULL) {
        return DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT;
    }
    if (!snapshot_is_valid(snapshot)) {
        return DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT;
    }
    if (!encode_snapshot(snapshot, &writer)) {
        return DAK_SYSTEM_PULSE_JSON_INTERNAL_LIMIT;
    }
    if (writer.length >= capacity) {
        return DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL;
    }

    (void)memcpy(buffer, writer.data, writer.length + 1u);
    *written = writer.length;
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
        case DAK_SYSTEM_PULSE_JSON_INTERNAL_LIMIT: return "internal-limit";
        default: return "unknown";
    }
}
