#include "dak/system/pulse.h"

#include <string.h>

static size_t bounded_name_length(const char *name)
{
    size_t length = 0u;

    while (length < DAK_SYSTEM_PULSE_NAME_CAPACITY && name[length] != '\0') {
        ++length;
    }
    return length;
}

static int registry_is_valid(const dak_system_pulse_registry_v1 *registry)
{
    return registry != NULL &&
        registry->struct_size == (uint32_t)sizeof(*registry) &&
        registry->abi_version == DAK_SYSTEM_PULSE_ABI_VERSION &&
        registry->freshness_window_ms != 0u &&
        registry->count <= DAK_SYSTEM_PULSE_COMPONENT_CAPACITY;
}

static int sample_is_valid(const dak_system_pulse_sample_v1 *sample)
{
    size_t name_length;

    if (sample == NULL) {
        return 0;
    }
    if (sample->struct_size != (uint32_t)sizeof(*sample) ||
        sample->abi_version != DAK_SYSTEM_PULSE_ABI_VERSION) {
        return 0;
    }
    if (sample->component_id == 0u || sample->generation == 0u) {
        return 0;
    }
    if ((unsigned)sample->state > (unsigned)DAK_SYSTEM_PULSE_STATE_UNAVAILABLE) {
        return 0;
    }

    name_length = bounded_name_length(sample->name);
    return name_length > 0u && name_length < DAK_SYSTEM_PULSE_NAME_CAPACITY;
}

static size_t find_index(
    const dak_system_pulse_registry_v1 *registry,
    uint32_t component_id
)
{
    size_t index;

    for (index = 0u; index < (size_t)registry->count; ++index) {
        if (registry->samples[index].component_id == component_id) {
            return index;
        }
    }
    return DAK_SYSTEM_PULSE_COMPONENT_CAPACITY;
}

dak_system_pulse_result dak_system_pulse_init(
    dak_system_pulse_registry_v1 *registry,
    uint64_t freshness_window_ms
)
{
    if (registry == NULL || freshness_window_ms == 0u) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }

    (void)memset(registry, 0, sizeof(*registry));
    registry->struct_size = (uint32_t)sizeof(*registry);
    registry->abi_version = DAK_SYSTEM_PULSE_ABI_VERSION;
    registry->freshness_window_ms = freshness_window_ms;
    return DAK_SYSTEM_PULSE_OK;
}

dak_system_pulse_result dak_system_pulse_publish(
    dak_system_pulse_registry_v1 *registry,
    const dak_system_pulse_sample_v1 *sample
)
{
    size_t index;

    if (!registry_is_valid(registry)) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }
    if (sample == NULL) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }
    if (sample->struct_size != (uint32_t)sizeof(*sample) ||
        sample->abi_version != DAK_SYSTEM_PULSE_ABI_VERSION) {
        return DAK_SYSTEM_PULSE_BAD_ABI;
    }
    if (!sample_is_valid(sample)) {
        return DAK_SYSTEM_PULSE_BAD_SAMPLE;
    }

    index = find_index(registry, sample->component_id);
    if (index < (size_t)registry->count) {
        const dak_system_pulse_sample_v1 *current = &registry->samples[index];

        if (sample->generation < current->generation) {
            return DAK_SYSTEM_PULSE_STALE_GENERATION;
        }
        if (sample->generation == current->generation &&
            sample->observed_at_ms < current->observed_at_ms) {
            return DAK_SYSTEM_PULSE_OUT_OF_ORDER;
        }
    } else {
        if (registry->count >= DAK_SYSTEM_PULSE_COMPONENT_CAPACITY) {
            return DAK_SYSTEM_PULSE_FULL;
        }
        index = (size_t)registry->count;
        ++registry->count;
    }

    (void)memcpy(&registry->samples[index], sample, sizeof(*sample));
    return DAK_SYSTEM_PULSE_OK;
}

const dak_system_pulse_sample_v1 *dak_system_pulse_find(
    const dak_system_pulse_registry_v1 *registry,
    uint32_t component_id
)
{
    size_t index;

    if (!registry_is_valid(registry) || component_id == 0u) {
        return NULL;
    }
    index = find_index(registry, component_id);
    if (index >= (size_t)registry->count) {
        return NULL;
    }
    return &registry->samples[index];
}

dak_system_pulse_result dak_system_pulse_snapshot(
    const dak_system_pulse_registry_v1 *registry,
    uint64_t now_ms,
    dak_system_pulse_summary_v1 *summary
)
{
    size_t index;

    if (!registry_is_valid(registry) || summary == NULL) {
        return DAK_SYSTEM_PULSE_INVALID_ARGUMENT;
    }

    (void)memset(summary, 0, sizeof(*summary));
    summary->struct_size = (uint32_t)sizeof(*summary);
    summary->abi_version = DAK_SYSTEM_PULSE_ABI_VERSION;
    summary->observed_at_ms = now_ms;
    summary->component_count = registry->count;
    summary->health = DAK_SYSTEM_PULSE_HEALTH_UNKNOWN;

    for (index = 0u; index < (size_t)registry->count; ++index) {
        const dak_system_pulse_sample_v1 *sample = &registry->samples[index];
        uint64_t age_ms;

        if (!sample_is_valid(sample)) {
            return DAK_SYSTEM_PULSE_BAD_SAMPLE;
        }
        if (sample->observed_at_ms > now_ms) {
            return DAK_SYSTEM_PULSE_CLOCK_REGRESSION;
        }

        age_ms = now_ms - sample->observed_at_ms;
        if (age_ms > registry->freshness_window_ms) {
            ++summary->stale_count;
        }

        if (index == 0u || sample->observed_at_ms < summary->oldest_sample_at_ms) {
            summary->oldest_sample_at_ms = sample->observed_at_ms;
        }
        if (index == 0u || sample->observed_at_ms > summary->newest_sample_at_ms) {
            summary->newest_sample_at_ms = sample->observed_at_ms;
        }

        switch (sample->state) {
            case DAK_SYSTEM_PULSE_STATE_UNKNOWN:
                ++summary->unknown_count;
                break;
            case DAK_SYSTEM_PULSE_STATE_STARTING:
                ++summary->starting_count;
                break;
            case DAK_SYSTEM_PULSE_STATE_HEALTHY:
                ++summary->healthy_count;
                break;
            case DAK_SYSTEM_PULSE_STATE_DEGRADED:
                ++summary->degraded_count;
                break;
            case DAK_SYSTEM_PULSE_STATE_FAILED:
                ++summary->failed_count;
                break;
            case DAK_SYSTEM_PULSE_STATE_UNAVAILABLE:
                ++summary->unavailable_count;
                break;
            default:
                return DAK_SYSTEM_PULSE_BAD_SAMPLE;
        }
    }

    if (summary->failed_count > 0u) {
        summary->health = DAK_SYSTEM_PULSE_HEALTH_FAILED;
    } else if (summary->degraded_count > 0u ||
        summary->unavailable_count > 0u || summary->stale_count > 0u) {
        summary->health = DAK_SYSTEM_PULSE_HEALTH_DEGRADED;
    } else if (summary->component_count > 0u &&
        summary->unknown_count == 0u && summary->starting_count == 0u) {
        summary->health = DAK_SYSTEM_PULSE_HEALTHY;
    }

    return DAK_SYSTEM_PULSE_OK;
}

const char *dak_system_pulse_state_name(dak_system_pulse_state state)
{
    switch (state) {
        case DAK_SYSTEM_PULSE_STATE_UNKNOWN: return "unknown";
        case DAK_SYSTEM_PULSE_STATE_STARTING: return "starting";
        case DAK_SYSTEM_PULSE_STATE_HEALTHY: return "healthy";
        case DAK_SYSTEM_PULSE_STATE_DEGRADED: return "degraded";
        case DAK_SYSTEM_PULSE_STATE_FAILED: return "failed";
        case DAK_SYSTEM_PULSE_STATE_UNAVAILABLE: return "unavailable";
        default: return "invalid";
    }
}

const char *dak_system_pulse_health_name(dak_system_pulse_health health)
{
    switch (health) {
        case DAK_SYSTEM_PULSE_HEALTH_UNKNOWN: return "unknown";
        case DAK_SYSTEM_PULSE_HEALTHY: return "healthy";
        case DAK_SYSTEM_PULSE_HEALTH_DEGRADED: return "degraded";
        case DAK_SYSTEM_PULSE_HEALTH_FAILED: return "failed";
        default: return "invalid";
    }
}

const char *dak_system_pulse_result_name(dak_system_pulse_result result)
{
    switch (result) {
        case DAK_SYSTEM_PULSE_OK: return "ok";
        case DAK_SYSTEM_PULSE_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_SYSTEM_PULSE_BAD_ABI: return "bad-abi";
        case DAK_SYSTEM_PULSE_BAD_SAMPLE: return "bad-sample";
        case DAK_SYSTEM_PULSE_FULL: return "capacity-full";
        case DAK_SYSTEM_PULSE_STALE_GENERATION: return "stale-generation";
        case DAK_SYSTEM_PULSE_OUT_OF_ORDER: return "out-of-order";
        case DAK_SYSTEM_PULSE_CLOCK_REGRESSION: return "clock-regression";
        default: return "invalid";
    }
}
