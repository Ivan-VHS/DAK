#include "dak/system/pulse.h"

#include <stdbool.h>
#include <string.h>

typedef struct pulse_json_writer {
    char *data;
    size_t capacity;
    size_t length;
    bool failed;
} pulse_json_writer;

static bool valid_service_state(uint32_t state) {
    return state >= (uint32_t)DAK_SYSTEM_PULSE_SERVICE_ONLINE &&
        state <= (uint32_t)DAK_SYSTEM_PULSE_SERVICE_QUARANTINED;
}

static bool valid_layer_maturity(uint32_t maturity) {
    return maturity >= (uint32_t)DAK_LAYER_MATURITY_SPECIFIED &&
        maturity <= (uint32_t)DAK_LAYER_MATURITY_HARDWARE_QUALIFIED;
}

static dak_system_pulse_status validate_input(
    const dak_system_pulse_input_v1 *input
) {
    if (input == NULL) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }
    if (input->struct_size != sizeof(*input) ||
        input->version != DAK_SYSTEM_PULSE_ABI_VERSION) {
        return DAK_SYSTEM_PULSE_INVALID_VERSION;
    }
    if (input->service_count > DAK_SYSTEM_PULSE_MAX_SERVICES ||
        input->layer_count > DAK_SYSTEM_PULSE_MAX_LAYERS) {
        return DAK_SYSTEM_PULSE_LIMIT_EXCEEDED;
    }
    if ((input->service_count != 0u && input->services == NULL) ||
        (input->layer_count != 0u && input->layers == NULL)) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }

    for (size_t index = 0u; index < input->service_count; ++index) {
        const dak_system_pulse_service_v1 *service = &input->services[index];
        if (service->struct_size != sizeof(*service) ||
            service->version != DAK_SYSTEM_PULSE_ABI_VERSION ||
            service->service_id == 0u || service->generation == 0u ||
            !valid_service_state(service->state) ||
            (service->flags & ~(uint32_t)DAK_SYSTEM_PULSE_SERVICE_KNOWN_FLAGS) != 0u ||
            service->last_transition_ticks > input->observed_ticks) {
            return DAK_SYSTEM_PULSE_INVALID_SERVICE;
        }
        for (size_t earlier = 0u; earlier < index; ++earlier) {
            if (input->services[earlier].service_id == service->service_id) {
                return DAK_SYSTEM_PULSE_DUPLICATE_SERVICE;
            }
        }
    }

    for (size_t index = 0u; index < input->layer_count; ++index) {
        const dak_system_pulse_layer_v1 *layer = &input->layers[index];
        const dak_layer_assessment_v1 *assessment = &layer->assessment;
        if (layer->struct_size != sizeof(*layer) ||
            layer->version != DAK_SYSTEM_PULSE_ABI_VERSION ||
            (layer->flags & ~(uint32_t)DAK_SYSTEM_PULSE_LAYER_KNOWN_FLAGS) != 0u ||
            assessment->struct_size != sizeof(*assessment) ||
            assessment->version != DAK_LAYER_MATRIX_VERSION ||
            dak_layer_matrix_get(assessment->id) == NULL ||
            !valid_layer_maturity((uint32_t)assessment->maturity)) {
            return DAK_SYSTEM_PULSE_INVALID_LAYER;
        }
        for (size_t earlier = 0u; earlier < index; ++earlier) {
            if (input->layers[earlier].assessment.id == assessment->id) {
                return DAK_SYSTEM_PULSE_DUPLICATE_LAYER;
            }
        }
    }

    return DAK_SYSTEM_PULSE_OK;
}

static void lower_health(
    dak_system_pulse_snapshot_v1 *snapshot,
    dak_system_pulse_health health
) {
    if (health > (dak_system_pulse_health)snapshot->health) {
        snapshot->health = (uint32_t)health;
    }
}

static void assess_services(
    const dak_system_pulse_input_v1 *input,
    dak_system_pulse_snapshot_v1 *snapshot
) {
    if (input->service_count == 0u) {
        snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_NO_SERVICE_DATA;
        lower_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
        return;
    }

    for (size_t index = 0u; index < input->service_count; ++index) {
        const dak_system_pulse_service_v1 *service = &input->services[index];
        const bool required =
            (service->flags & DAK_SYSTEM_PULSE_SERVICE_REQUIRED) != 0u;
        const bool stale = input->stale_after_ticks != 0u &&
            input->observed_ticks - service->last_transition_ticks >
                input->stale_after_ticks;

        ++snapshot->services_seen;
        if (stale) {
            ++snapshot->services_stale;
            snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_STALE_SERVICE;
            lower_health(snapshot, required ? DAK_SYSTEM_PULSE_BLOCKED :
                DAK_SYSTEM_PULSE_DEGRADED);
        }

        switch ((dak_system_pulse_service_state)service->state) {
        case DAK_SYSTEM_PULSE_SERVICE_ONLINE:
            ++snapshot->services_online;
            if (required && stale) {
                ++snapshot->required_services_unavailable;
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_REQUIRED_SERVICE_UNAVAILABLE;
            }
            break;
        case DAK_SYSTEM_PULSE_SERVICE_STARTING:
        case DAK_SYSTEM_PULSE_SERVICE_RESTARTING:
            ++snapshot->services_transitioning;
            lower_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
            if (required) {
                ++snapshot->required_services_unavailable;
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_REQUIRED_SERVICE_UNAVAILABLE;
            } else {
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE;
            }
            break;
        case DAK_SYSTEM_PULSE_SERVICE_STOPPED:
            ++snapshot->services_stopped;
            lower_health(snapshot, required ? DAK_SYSTEM_PULSE_BLOCKED :
                DAK_SYSTEM_PULSE_DEGRADED);
            if (required) {
                ++snapshot->required_services_unavailable;
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_REQUIRED_SERVICE_UNAVAILABLE;
            } else {
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE;
            }
            break;
        case DAK_SYSTEM_PULSE_SERVICE_FAILED:
            ++snapshot->services_failed;
            lower_health(snapshot, required ? DAK_SYSTEM_PULSE_BLOCKED :
                DAK_SYSTEM_PULSE_DEGRADED);
            if (required) {
                ++snapshot->required_services_unavailable;
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_REQUIRED_SERVICE_UNAVAILABLE;
            } else {
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE;
            }
            break;
        case DAK_SYSTEM_PULSE_SERVICE_QUARANTINED:
            ++snapshot->services_quarantined;
            lower_health(snapshot, required ? DAK_SYSTEM_PULSE_BLOCKED :
                DAK_SYSTEM_PULSE_DEGRADED);
            if (required) {
                ++snapshot->required_services_unavailable;
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_REQUIRED_SERVICE_UNAVAILABLE;
            } else {
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE;
            }
            break;
        default:
            /* Validation makes this path unreachable. */
            break;
        }
    }
}

static void assess_layers(
    const dak_system_pulse_input_v1 *input,
    dak_system_pulse_snapshot_v1 *snapshot
) {
    if (input->layer_count == 0u) {
        snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_NO_LAYER_DATA;
        lower_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
        return;
    }

    for (size_t index = 0u; index < input->layer_count; ++index) {
        const dak_system_pulse_layer_v1 *layer = &input->layers[index];
        const dak_layer_assessment_v1 *assessment = &layer->assessment;
        const dak_layer_profile_v1 *profile = dak_layer_matrix_get(assessment->id);
        const uint32_t maturity = (uint32_t)assessment->maturity;
        const bool required =
            (layer->flags & DAK_SYSTEM_PULSE_LAYER_REQUIRED) != 0u;

        ++snapshot->layers_seen;
        if (maturity >= (uint32_t)DAK_LAYER_MATURITY_INTEGRATED) {
            ++snapshot->layers_integrated;
        } else {
            if (required) {
                ++snapshot->required_layers_unintegrated;
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_REQUIRED_LAYER_UNINTEGRATED;
                lower_health(snapshot, DAK_SYSTEM_PULSE_BLOCKED);
            } else {
                lower_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
            }
        }

        if (maturity >= (uint32_t)DAK_LAYER_MATURITY_TARGET_TESTED) {
            ++snapshot->layers_target_tested;
        } else {
            snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_LAYER_NOT_TARGET_TESTED;
            lower_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
        }

        if (profile->physical_hardware_required != 0u) {
            if (maturity >= (uint32_t)DAK_LAYER_MATURITY_HARDWARE_QUALIFIED) {
                ++snapshot->layers_hardware_qualified;
            } else {
                snapshot->flags |= DAK_SYSTEM_PULSE_FLAG_HARDWARE_NOT_QUALIFIED;
                lower_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
            }
        }
    }
}

dak_system_pulse_status dak_system_pulse_build(
    const dak_system_pulse_input_v1 *input,
    dak_system_pulse_snapshot_v1 *snapshot
) {
    dak_system_pulse_snapshot_v1 next;
    dak_system_pulse_status status;

    if (snapshot == NULL) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }
    status = validate_input(input);
    if (status != DAK_SYSTEM_PULSE_OK) {
        return status;
    }

    (void)memset(&next, 0, sizeof(next));
    next.struct_size = (uint32_t)sizeof(next);
    next.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    next.health = (uint32_t)DAK_SYSTEM_PULSE_HEALTHY;
    next.observed_ticks = input->observed_ticks;
    assess_services(input, &next);
    assess_layers(input, &next);
    *snapshot = next;
    return DAK_SYSTEM_PULSE_OK;
}


static bool snapshot_valid(const dak_system_pulse_snapshot_v1 *snapshot) {
    const uint64_t service_states = (uint64_t)snapshot->services_online +
        (uint64_t)snapshot->services_transitioning +
        (uint64_t)snapshot->services_stopped +
        (uint64_t)snapshot->services_failed +
        (uint64_t)snapshot->services_quarantined;

    if (snapshot->health > (uint32_t)DAK_SYSTEM_PULSE_BLOCKED ||
        (snapshot->flags & ~(uint32_t)DAK_SYSTEM_PULSE_KNOWN_FLAGS) != 0u ||
        snapshot->services_seen > DAK_SYSTEM_PULSE_MAX_SERVICES ||
        service_states != snapshot->services_seen ||
        snapshot->services_stale > snapshot->services_seen ||
        snapshot->required_services_unavailable > snapshot->services_seen ||
        snapshot->layers_seen > DAK_SYSTEM_PULSE_MAX_LAYERS ||
        snapshot->layers_integrated > snapshot->layers_seen ||
        snapshot->layers_target_tested > snapshot->layers_integrated ||
        snapshot->layers_hardware_qualified > snapshot->layers_target_tested ||
        snapshot->required_layers_unintegrated >
            snapshot->layers_seen - snapshot->layers_integrated) {
        return false;
    }
    return true;
}

static void json_append_char(pulse_json_writer *writer, char value) {
    if (writer->failed) {
        return;
    }
    if (writer->length >= writer->capacity) {
        writer->failed = true;
        return;
    }
    writer->data[writer->length] = value;
    ++writer->length;
}

static void json_append_text(pulse_json_writer *writer, const char *text) {
    for (size_t index = 0u; text[index] != '\0'; ++index) {
        json_append_char(writer, text[index]);
    }
}

static void json_append_u64(pulse_json_writer *writer, uint64_t value) {
    char digits[20];
    size_t count = 0u;

    do {
        digits[count] = (char)('0' + (value % UINT64_C(10)));
        ++count;
        value /= UINT64_C(10);
    } while (value != 0u);

    while (count != 0u) {
        --count;
        json_append_char(writer, digits[count]);
    }
}

static void json_append_u32(pulse_json_writer *writer, uint32_t value) {
    json_append_u64(writer, (uint64_t)value);
}

static bool write_snapshot_json(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *output,
    size_t output_capacity,
    size_t *written
) {
    pulse_json_writer writer = {output, output_capacity, 0u, false};

    json_append_text(&writer,
        "{\"schema\":\"dak.system-pulse.snapshot.v1\",\"health\":\"");
    json_append_text(&writer, dak_system_pulse_health_name(snapshot->health));
    json_append_text(&writer, "\",\"flags\":");
    json_append_u32(&writer, snapshot->flags);
    json_append_text(&writer, ",\"observed_ticks\":\"");
    json_append_u64(&writer, snapshot->observed_ticks);
    json_append_text(&writer, "\",\"services\":{\"seen\":");
    json_append_u32(&writer, snapshot->services_seen);
    json_append_text(&writer, ",\"online\":");
    json_append_u32(&writer, snapshot->services_online);
    json_append_text(&writer, ",\"transitioning\":");
    json_append_u32(&writer, snapshot->services_transitioning);
    json_append_text(&writer, ",\"stopped\":");
    json_append_u32(&writer, snapshot->services_stopped);
    json_append_text(&writer, ",\"failed\":");
    json_append_u32(&writer, snapshot->services_failed);
    json_append_text(&writer, ",\"quarantined\":");
    json_append_u32(&writer, snapshot->services_quarantined);
    json_append_text(&writer, ",\"stale\":");
    json_append_u32(&writer, snapshot->services_stale);
    json_append_text(&writer, ",\"required_unavailable\":");
    json_append_u32(&writer, snapshot->required_services_unavailable);
    json_append_text(&writer, "},\"layers\":{\"seen\":");
    json_append_u32(&writer, snapshot->layers_seen);
    json_append_text(&writer, ",\"integrated\":");
    json_append_u32(&writer, snapshot->layers_integrated);
    json_append_text(&writer, ",\"target_tested\":");
    json_append_u32(&writer, snapshot->layers_target_tested);
    json_append_text(&writer, ",\"hardware_qualified\":");
    json_append_u32(&writer, snapshot->layers_hardware_qualified);
    json_append_text(&writer, ",\"required_unintegrated\":");
    json_append_u32(&writer, snapshot->required_layers_unintegrated);
    json_append_text(&writer, "}}");

    if (writer.failed || writer.length >= writer.capacity) {
        return false;
    }
    writer.data[writer.length] = '\0';
    *written = writer.length + 1u;
    return true;
}

dak_system_pulse_status dak_system_pulse_format_json_v1(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *output,
    size_t output_capacity,
    size_t *required_size
) {
    char encoded[DAK_SYSTEM_PULSE_JSON_MAX_SIZE];
    size_t encoded_size = 0u;

    if (snapshot == NULL || required_size == NULL ||
        (output == NULL && output_capacity != 0u)) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }
    if (snapshot->struct_size != sizeof(*snapshot) ||
        snapshot->version != DAK_SYSTEM_PULSE_ABI_VERSION) {
        return DAK_SYSTEM_PULSE_INVALID_VERSION;
    }
    if (!snapshot_valid(snapshot)) {
        return DAK_SYSTEM_PULSE_INVALID_SNAPSHOT;
    }
    if (!write_snapshot_json(snapshot, encoded, sizeof(encoded), &encoded_size)) {
        return DAK_SYSTEM_PULSE_INVALID_SNAPSHOT;
    }

    *required_size = encoded_size;
    if (output == NULL) {
        return DAK_SYSTEM_PULSE_OK;
    }
    if (output_capacity < encoded_size) {
        return DAK_SYSTEM_PULSE_BUFFER_TOO_SMALL;
    }

    (void)memcpy(output, encoded, encoded_size);
    return DAK_SYSTEM_PULSE_OK;
}

const char *dak_system_pulse_health_name(uint32_t health) {
    switch ((dak_system_pulse_health)health) {
    case DAK_SYSTEM_PULSE_HEALTHY: return "healthy";
    case DAK_SYSTEM_PULSE_DEGRADED: return "degraded";
    case DAK_SYSTEM_PULSE_BLOCKED: return "blocked";
    default: return "unknown";
    }
}

const char *dak_system_pulse_status_name(dak_system_pulse_status status) {
    switch (status) {
    case DAK_SYSTEM_PULSE_OK: return "ok";
    case DAK_SYSTEM_PULSE_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_SYSTEM_PULSE_INVALID_VERSION: return "invalid-version";
    case DAK_SYSTEM_PULSE_LIMIT_EXCEEDED: return "limit-exceeded";
    case DAK_SYSTEM_PULSE_INVALID_SERVICE: return "invalid-service";
    case DAK_SYSTEM_PULSE_DUPLICATE_SERVICE: return "duplicate-service";
    case DAK_SYSTEM_PULSE_INVALID_LAYER: return "invalid-layer";
    case DAK_SYSTEM_PULSE_DUPLICATE_LAYER: return "duplicate-layer";
    case DAK_SYSTEM_PULSE_OUTPUT_TOO_SMALL: return "output-too-small";
    case DAK_SYSTEM_PULSE_INVALID_SNAPSHOT: return "invalid-snapshot";
    default: return "unknown";
    }
}
