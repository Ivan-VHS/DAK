#include "system_pulse.h"

#include <string.h>

#define DAK_SYSTEM_PULSE_SERVICE_FLAGS DAK_SYSTEM_PULSE_SERVICE_REQUIRED
#define DAK_SYSTEM_PULSE_LAYER_FLAGS DAK_SYSTEM_PULSE_LAYER_REQUIRED

static int service_state_valid(dak_system_service_state state)
{
    return state >= DAK_SYSTEM_SERVICE_STARTING &&
        state <= DAK_SYSTEM_SERVICE_FAILED;
}

static int service_unavailable(dak_system_service_state state)
{
    return state == DAK_SYSTEM_SERVICE_STOPPED ||
        state == DAK_SYSTEM_SERVICE_FAILED;
}

static int service_transitioning(dak_system_service_state state)
{
    return state == DAK_SYSTEM_SERVICE_STARTING ||
        state == DAK_SYSTEM_SERVICE_STOPPING;
}

static int service_is_stale(
    const dak_system_service_observation_v1 *service,
    const dak_system_pulse_input_v1 *input
)
{
    if (input->stale_after_ticks == 0u) {
        return 0;
    }

    return input->now_tick - service->observed_at_tick >
        input->stale_after_ticks;
}

static dak_system_pulse_status validate_service(
    const dak_system_service_observation_v1 *service,
    const dak_system_pulse_input_v1 *input
)
{
    if (service->struct_size < (uint32_t)sizeof(*service) ||
        service->version != DAK_SYSTEM_PULSE_ABI_VERSION ||
        service->service_id == 0u || service->generation == 0u ||
        !service_state_valid(service->state) ||
        (service->flags & (uint32_t)~DAK_SYSTEM_PULSE_SERVICE_FLAGS) != 0u ||
        service->reserved != 0u) {
        return DAK_SYSTEM_PULSE_INVALID_SERVICE;
    }

    if (service->observed_at_tick > input->now_tick ||
        service->last_transition_tick > service->observed_at_tick) {
        return DAK_SYSTEM_PULSE_FUTURE_TIMESTAMP;
    }

    return DAK_SYSTEM_PULSE_OK;
}

static dak_system_pulse_status validate_layer(
    const dak_system_layer_observation_v1 *layer
)
{
    dak_layer_assessment_v1 expected;
    const dak_layer_assessment_v1 *actual = &layer->assessment;

    if (layer->struct_size < (uint32_t)sizeof(*layer) ||
        layer->version != DAK_SYSTEM_PULSE_ABI_VERSION ||
        (layer->flags & (uint32_t)~DAK_SYSTEM_PULSE_LAYER_FLAGS) != 0u ||
        layer->reserved != 0u ||
        actual->struct_size < (uint32_t)sizeof(*actual) ||
        actual->version != DAK_LAYER_MATRIX_VERSION) {
        return DAK_SYSTEM_PULSE_INVALID_LAYER;
    }

    if (dak_layer_matrix_assess(actual->id, actual->evidence, &expected) !=
        DAK_LAYER_MATRIX_OK) {
        return DAK_SYSTEM_PULSE_INVALID_LAYER;
    }

    if (actual->maturity != expected.maturity ||
        actual->missing_integration_evidence != expected.missing_integration_evidence ||
        actual->missing_target_evidence != expected.missing_target_evidence ||
        actual->missing_hardware_evidence != expected.missing_hardware_evidence) {
        return DAK_SYSTEM_PULSE_INCONSISTENT_ASSESSMENT;
    }

    return DAK_SYSTEM_PULSE_OK;
}

static dak_system_pulse_status validate_input(
    const dak_system_pulse_input_v1 *input
)
{
    size_t index;
    size_t previous;

    if (input == NULL || input->struct_size < (uint32_t)sizeof(*input) ||
        input->reserved != 0u ||
        (input->service_count > 0u && input->services == NULL) ||
        (input->layer_count > 0u && input->layers == NULL)) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }
    if (input->version != DAK_SYSTEM_PULSE_ABI_VERSION) {
        return DAK_SYSTEM_PULSE_UNSUPPORTED_VERSION;
    }
    if (input->service_count > DAK_SYSTEM_PULSE_MAX_SERVICES ||
        input->layer_count > DAK_SYSTEM_PULSE_MAX_LAYERS) {
        return DAK_SYSTEM_PULSE_CAPACITY_EXCEEDED;
    }

    for (index = 0u; index < input->service_count; ++index) {
        dak_system_pulse_status status = validate_service(&input->services[index], input);
        if (status != DAK_SYSTEM_PULSE_OK) {
            return status;
        }
        for (previous = 0u; previous < index; ++previous) {
            if (input->services[previous].service_id == input->services[index].service_id) {
                return DAK_SYSTEM_PULSE_DUPLICATE_SERVICE;
            }
        }
    }

    for (index = 0u; index < input->layer_count; ++index) {
        dak_system_pulse_status status = validate_layer(&input->layers[index]);
        if (status != DAK_SYSTEM_PULSE_OK) {
            return status;
        }
        for (previous = 0u; previous < index; ++previous) {
            if (input->layers[previous].assessment.id == input->layers[index].assessment.id) {
                return DAK_SYSTEM_PULSE_DUPLICATE_LAYER;
            }
        }
    }

    return DAK_SYSTEM_PULSE_OK;
}

static void raise_health(
    dak_system_pulse_snapshot_v1 *snapshot,
    dak_system_pulse_health health
)
{
    if (health > snapshot->health) {
        snapshot->health = health;
    }
}

static void evaluate_services(
    const dak_system_pulse_input_v1 *input,
    dak_system_pulse_snapshot_v1 *snapshot
)
{
    size_t index;

    snapshot->service_count = (uint32_t)input->service_count;
    if (input->service_count == 0u) {
        raise_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
        return;
    }

    for (index = 0u; index < input->service_count; ++index) {
        const dak_system_service_observation_v1 *service = &input->services[index];
        const int required = (service->flags & DAK_SYSTEM_PULSE_SERVICE_REQUIRED) != 0u;
        const int stale = service_is_stale(service, input);
        const int unavailable = service_unavailable(service->state);
        const int transitioning = service_transitioning(service->state);

        if (stale) {
            ++snapshot->stale_services;
        }
        if (unavailable) {
            ++snapshot->unavailable_services;
        }
        if (transitioning) {
            ++snapshot->transitioning_services;
        }

        if (service->state == DAK_SYSTEM_SERVICE_RUNNING && !stale) {
            ++snapshot->healthy_services;
            continue;
        }

        if (required && (stale || unavailable)) {
            ++snapshot->blocked_services;
            raise_health(snapshot, DAK_SYSTEM_PULSE_BLOCKED);
        } else {
            ++snapshot->degraded_services;
            raise_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
        }
    }
}

static void evaluate_layers(
    const dak_system_pulse_input_v1 *input,
    dak_system_pulse_snapshot_v1 *snapshot
)
{
    size_t index;

    snapshot->layer_count = (uint32_t)input->layer_count;
    if (input->layer_count == 0u) {
        raise_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
        return;
    }

    for (index = 0u; index < input->layer_count; ++index) {
        const dak_system_layer_observation_v1 *layer = &input->layers[index];
        const dak_layer_assessment_v1 *assessment = &layer->assessment;
        const dak_layer_profile_v1 *profile = dak_layer_matrix_get(assessment->id);
        const int required = (layer->flags & DAK_SYSTEM_PULSE_LAYER_REQUIRED) != 0u;
        const int integrated = assessment->maturity >= DAK_LAYER_MATURITY_INTEGRATED;
        const int target_tested = assessment->maturity >= DAK_LAYER_MATURITY_TARGET_TESTED;
        const int hardware_required = profile->physical_hardware_required != 0u;
        const int hardware_qualified =
            assessment->maturity == DAK_LAYER_MATURITY_HARDWARE_QUALIFIED;

        if (integrated) {
            ++snapshot->integrated_layers;
        }
        if (target_tested) {
            ++snapshot->target_tested_layers;
        } else {
            ++snapshot->target_unverified_layers;
            raise_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
        }
        if (hardware_required && hardware_qualified) {
            ++snapshot->hardware_qualified_layers;
        } else if (hardware_required) {
            ++snapshot->hardware_unqualified_layers;
            raise_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
        }

        if (required && !integrated) {
            ++snapshot->required_layers_blocked;
            raise_health(snapshot, DAK_SYSTEM_PULSE_BLOCKED);
        } else if (!integrated) {
            raise_health(snapshot, DAK_SYSTEM_PULSE_DEGRADED);
        }
    }
}

dak_system_pulse_status dak_system_pulse_build(
    const dak_system_pulse_input_v1 *input,
    dak_system_pulse_snapshot_v1 *out_snapshot
)
{
    dak_system_pulse_snapshot_v1 candidate;
    dak_system_pulse_status status;

    if (out_snapshot == NULL) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }

    status = validate_input(input);
    if (status != DAK_SYSTEM_PULSE_OK) {
        return status;
    }

    (void)memset(&candidate, 0, sizeof(candidate));
    candidate.struct_size = (uint32_t)sizeof(candidate);
    candidate.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    candidate.health = DAK_SYSTEM_PULSE_HEALTHY;
    candidate.generated_at_tick = input->now_tick;

    evaluate_services(input, &candidate);
    evaluate_layers(input, &candidate);
    (void)memcpy(out_snapshot, &candidate, sizeof(candidate));
    return DAK_SYSTEM_PULSE_OK;
}

const char *dak_system_pulse_status_name(dak_system_pulse_status status)
{
    switch (status) {
        case DAK_SYSTEM_PULSE_OK: return "ok";
        case DAK_SYSTEM_PULSE_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_SYSTEM_PULSE_UNSUPPORTED_VERSION: return "unsupported-version";
        case DAK_SYSTEM_PULSE_CAPACITY_EXCEEDED: return "capacity-exceeded";
        case DAK_SYSTEM_PULSE_INVALID_SERVICE: return "invalid-service";
        case DAK_SYSTEM_PULSE_DUPLICATE_SERVICE: return "duplicate-service";
        case DAK_SYSTEM_PULSE_INVALID_LAYER: return "invalid-layer";
        case DAK_SYSTEM_PULSE_DUPLICATE_LAYER: return "duplicate-layer";
        case DAK_SYSTEM_PULSE_FUTURE_TIMESTAMP: return "future-timestamp";
        case DAK_SYSTEM_PULSE_INCONSISTENT_ASSESSMENT: return "inconsistent-assessment";
        default: return "unknown";
    }
}

const char *dak_system_pulse_health_name(dak_system_pulse_health health)
{
    switch (health) {
        case DAK_SYSTEM_PULSE_HEALTHY: return "healthy";
        case DAK_SYSTEM_PULSE_DEGRADED: return "degraded";
        case DAK_SYSTEM_PULSE_BLOCKED: return "blocked";
        default: return "unknown";
    }
}
