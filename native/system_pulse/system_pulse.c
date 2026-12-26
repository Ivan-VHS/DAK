#include "dak/system/pulse.h"

#include <stdbool.h>
#include <string.h>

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
