#include "dak/gaming/placement.h"

#include <string.h>

static int provider_id_valid(const char *provider_id) {
    if (provider_id == NULL) return 0;

    for (size_t i = 0U; i < DAK_GAMING_PROVIDER_ID_MAX; ++i) {
        if (provider_id[i] == '\0') return i != 0U;
    }
    return 0;
}

static int cpu_class_valid(DakGamingCpuClass cpu_class) {
    return cpu_class == DAK_GAMING_CPU_STANDARD ||
           cpu_class == DAK_GAMING_CPU_PERFORMANCE ||
           cpu_class == DAK_GAMING_CPU_EFFICIENCY;
}

static void mask_set(DakGamingCpuMask *mask, uint32_t logical_id) {
    const size_t word_index = (size_t)(logical_id / 64U);
    const unsigned bit_index = (unsigned)(logical_id % 64U);
    mask->words[word_index] |= UINT64_C(1) << bit_index;
}

static int mask_valid(const DakGamingCpuMask *mask, size_t required_words) {
    return mask->words != NULL && mask->word_count >= required_words;
}

static void placement_reset_counts(DakGamingPlacement *placement) {
    placement->required_word_count = 0U;
    placement->online_cpu_count = 0U;
    placement->critical_cpu_count = 0U;
    placement->background_cpu_count = 0U;
    placement->can_apply_native_request = 0U;
    placement->degraded = 0U;
}

DakGamingStatus dak_gaming_placement_build(
    const DakGamingTopology *topology,
    int prefer_performance_cores,
    DakGamingPlacement *placement
) {
    if (placement == NULL) return DAK_GAMING_INVALID_ARGUMENT;
    placement_reset_counts(placement);

    if (topology == NULL || topology->cpus == NULL ||
        topology->cpu_count == 0U ||
        topology->cpu_count > DAK_GAMING_MAX_TOPOLOGY_CPUS ||
        topology->generation == 0U ||
        (prefer_performance_cores != 0 && prefer_performance_cores != 1) ||
        (topology->authority != DAK_GAMING_TOPOLOGY_READ_ONLY &&
         topology->authority != DAK_GAMING_TOPOLOGY_NATIVE_VERIFIED)) {
        return DAK_GAMING_INVALID_ARGUMENT;
    }

    uint32_t maximum_logical_id = 0U;
    size_t online_count = 0U;
    size_t performance_count = 0U;
    size_t background_class_count = 0U;

    for (size_t i = 0U; i < topology->cpu_count; ++i) {
        const DakGamingCpuRecord *cpu = &topology->cpus[i];
        if (cpu->logical_id > UINT32_C(65535) ||
            cpu->core_id > UINT32_C(65535) ||
            !cpu_class_valid(cpu->cpu_class) ||
            cpu->online > 1U || cpu->capacity == 0U ||
            cpu->capacity > UINT32_C(1000000000)) {
            return DAK_GAMING_INVALID_TOPOLOGY;
        }

        for (size_t previous = 0U; previous < i; ++previous) {
            if (topology->cpus[previous].logical_id == cpu->logical_id) {
                return DAK_GAMING_DUPLICATE_CPU;
            }
        }

        if (cpu->logical_id > maximum_logical_id) {
            maximum_logical_id = cpu->logical_id;
        }
        if (cpu->online != 0U) {
            ++online_count;
            if (cpu->cpu_class == DAK_GAMING_CPU_PERFORMANCE) {
                ++performance_count;
            } else {
                ++background_class_count;
            }
        }
    }

    if (online_count == 0U) return DAK_GAMING_INVALID_TOPOLOGY;

    const size_t required_words =
        (size_t)(maximum_logical_id / 64U) + 1U;
    placement->required_word_count = required_words;

    if (!mask_valid(&placement->online, required_words) ||
        !mask_valid(&placement->critical, required_words) ||
        !mask_valid(&placement->background, required_words)) {
        return DAK_GAMING_OUTPUT_TOO_SMALL;
    }

    if (required_words > SIZE_MAX / sizeof(uint64_t)) {
        return DAK_GAMING_INVALID_TOPOLOGY;
    }

    const size_t mask_bytes = required_words * sizeof(uint64_t);
    (void)memset(placement->online.words, 0, mask_bytes);
    (void)memset(placement->critical.words, 0, mask_bytes);
    (void)memset(placement->background.words, 0, mask_bytes);

    const int native_verified =
        topology->authority == DAK_GAMING_TOPOLOGY_NATIVE_VERIFIED;
    const int has_background_class = background_class_count > 0U;
    const int can_partition =
        native_verified && prefer_performance_cores != 0 &&
        performance_count > 0U && has_background_class;

    for (size_t i = 0U; i < topology->cpu_count; ++i) {
        const DakGamingCpuRecord *cpu = &topology->cpus[i];
        if (cpu->online == 0U) continue;

        mask_set(&placement->online, cpu->logical_id);
        ++placement->online_cpu_count;

        if (can_partition) {
            if (cpu->cpu_class == DAK_GAMING_CPU_PERFORMANCE) {
                mask_set(&placement->critical, cpu->logical_id);
                ++placement->critical_cpu_count;
            } else {
                mask_set(&placement->background, cpu->logical_id);
                ++placement->background_cpu_count;
            }
        } else {
            mask_set(&placement->critical, cpu->logical_id);
            ++placement->critical_cpu_count;

            if (native_verified && has_background_class &&
                cpu->cpu_class != DAK_GAMING_CPU_PERFORMANCE) {
                mask_set(&placement->background, cpu->logical_id);
                ++placement->background_cpu_count;
            }
        }
    }

    if (!native_verified) {
        (void)memcpy(placement->critical.words, placement->online.words,
                     mask_bytes);
        (void)memcpy(placement->background.words, placement->online.words,
                     mask_bytes);
        placement->critical_cpu_count = online_count;
        placement->background_cpu_count = online_count;
        placement->degraded = 1U;
    } else if (!has_background_class) {
        (void)memcpy(placement->background.words, placement->online.words,
                     mask_bytes);
        placement->background_cpu_count = online_count;
        placement->degraded = 1U;
    }

    if (prefer_performance_cores != 0 && performance_count == 0U) {
        placement->degraded = 1U;
    }

    placement->can_apply_native_request = native_verified ? 1U : 0U;

    return placement->degraded != 0U
        ? DAK_GAMING_DEGRADED
        : DAK_GAMING_OK;
}

DakGamingStatus dak_gaming_efficiency_calculate(
    const DakGamingEnergyWindow *window,
    DakGamingEfficiency *efficiency
) {
    if (window == NULL || efficiency == NULL) {
        return DAK_GAMING_INVALID_ARGUMENT;
    }
    efficiency->frames_per_joule = 0.0;
    efficiency->joules_per_frame = 0.0;

    if (window->valid == 0U || !provider_id_valid(window->provider_id) ||
        window->end_monotonic_ns <= window->start_monotonic_ns ||
        window->energy_microjoules == 0U ||
        window->presented_frames == 0U) {
        return DAK_GAMING_INVALID_ENERGY_WINDOW;
    }

    const double joules =
        (double)window->energy_microjoules / 1000000.0;
    efficiency->frames_per_joule =
        (double)window->presented_frames / joules;
    efficiency->joules_per_frame =
        joules / (double)window->presented_frames;

    if (efficiency->frames_per_joule <= 0.0 ||
        efficiency->joules_per_frame <= 0.0) {
        efficiency->frames_per_joule = 0.0;
        efficiency->joules_per_frame = 0.0;
        return DAK_GAMING_INVALID_ENERGY_WINDOW;
    }

    return DAK_GAMING_OK;
}

DakGamingStatus dak_gaming_efficiency_ratio(
    const DakGamingEfficiency *candidate,
    const DakGamingEfficiency *baseline,
    double *ratio
) {
    if (candidate == NULL || baseline == NULL || ratio == NULL) {
        return DAK_GAMING_INVALID_ARGUMENT;
    }
    *ratio = 0.0;

    if (!(candidate->frames_per_joule > 0.0) ||
        !(baseline->frames_per_joule > 0.0)) {
        return DAK_GAMING_INVALID_ENERGY_WINDOW;
    }

    *ratio = candidate->frames_per_joule / baseline->frames_per_joule;
    if (*ratio <= 0.0 || *ratio > 1.0e300) {
        *ratio = 0.0;
        return DAK_GAMING_INVALID_ENERGY_WINDOW;
    }
    return DAK_GAMING_OK;
}

const char *dak_gaming_status_name(DakGamingStatus status) {
    switch (status) {
    case DAK_GAMING_OK: return "ok";
    case DAK_GAMING_DEGRADED: return "degraded";
    case DAK_GAMING_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_GAMING_INVALID_TOPOLOGY: return "invalid-topology";
    case DAK_GAMING_DUPLICATE_CPU: return "duplicate-cpu";
    case DAK_GAMING_OUTPUT_TOO_SMALL: return "output-too-small";
    case DAK_GAMING_INVALID_ENERGY_WINDOW: return "invalid-energy-window";
    default: return "unknown";
    }
}
