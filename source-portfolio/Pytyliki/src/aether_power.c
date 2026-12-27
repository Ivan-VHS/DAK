#define _POSIX_C_SOURCE 200809L
#include "aether_power.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

#if defined(_WIN32)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef WINVER
#define WINVER _WIN32_WINNT
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__linux__)
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#endif

#define AETHER_KNOWN_FLAGS \
    (PL_AETHER_FLAG_AC_ONLINE | PL_AETHER_FLAG_ON_BATTERY | \
     PL_AETHER_FLAG_DISPLAY_ON | PL_AETHER_FLAG_LID_CLOSED | \
     PL_AETHER_FLAG_BATTERY_PRESENT | \
     PL_AETHER_FLAG_BATTERY_PERCENT_VALID | \
     PL_AETHER_FLAG_DISCHARGE_POWER_VALID | PL_AETHER_FLAG_CPU_COUNT_VALID)

#define AETHER_KNOWN_METRICS \
    (PL_AETHER_METRIC_PACKAGE_POWER | PL_AETHER_METRIC_BATTERY_DISCHARGE | \
     PL_AETHER_METRIC_PACKAGE_C10 | PL_AETHER_METRIC_CORE_C6 | \
     PL_AETHER_METRIC_GPU_RC6 | PL_AETHER_METRIC_NVME_PS4)

#define AETHER_KNOWN_CONTEXT_FLAGS \
    (PL_AETHER_CONTEXT_INTERACTIVE | PL_AETHER_CONTEXT_AUDIO_ACTIVE | \
     PL_AETHER_CONTEXT_REALTIME_NETWORK | \
     PL_AETHER_CONTEXT_PERFORMANCE_REQUESTED)

static uint64_t monotonic_now_ns(void) {
#if defined(_WIN32)
    return (uint64_t)GetTickCount64() * UINT64_C(1000000);
#elif defined(__linux__)
    struct timespec value;
    if (clock_gettime(CLOCK_MONOTONIC, &value) != 0) return 0U;
    if ((uint64_t)value.tv_sec > UINT64_MAX / UINT64_C(1000000000)) return 0U;
    return (uint64_t)value.tv_sec * UINT64_C(1000000000) +
           (uint64_t)value.tv_nsec;
#else
    return 0U;
#endif
}

pl_aether_status pl_aether_snapshot_validate(const pl_aether_snapshot *snapshot) {
    if (snapshot == NULL) return PL_AETHER_INVALID_ARGUMENT;
    if (snapshot->abi_version != PL_AETHER_ABI_VERSION ||
        snapshot->struct_size < (uint32_t)sizeof(*snapshot))
        return PL_AETHER_INVALID_ABI;
    if (snapshot->sample_monotonic_ns == 0U ||
        (snapshot->flags & ~AETHER_KNOWN_FLAGS) != 0U ||
        (snapshot->valid_metrics & ~AETHER_KNOWN_METRICS) != 0U)
        return PL_AETHER_INVALID_SNAPSHOT;
    if ((snapshot->flags & PL_AETHER_FLAG_AC_ONLINE) != 0U &&
        (snapshot->flags & PL_AETHER_FLAG_ON_BATTERY) != 0U)
        return PL_AETHER_INVALID_SNAPSHOT;
    if ((snapshot->flags & PL_AETHER_FLAG_BATTERY_PERCENT_VALID) != 0U &&
        ((snapshot->flags & PL_AETHER_FLAG_BATTERY_PRESENT) == 0U ||
         snapshot->battery_percent > 100U))
        return PL_AETHER_INVALID_SNAPSHOT;
    if ((snapshot->flags & PL_AETHER_FLAG_CPU_COUNT_VALID) != 0U &&
        snapshot->online_cpu_count == 0U)
        return PL_AETHER_INVALID_SNAPSHOT;
    if ((snapshot->flags & PL_AETHER_FLAG_DISCHARGE_POWER_VALID) != 0U &&
        ((snapshot->flags & (PL_AETHER_FLAG_ON_BATTERY |
                             PL_AETHER_FLAG_BATTERY_PRESENT)) !=
         (PL_AETHER_FLAG_ON_BATTERY | PL_AETHER_FLAG_BATTERY_PRESENT) ||
         (snapshot->valid_metrics & PL_AETHER_METRIC_BATTERY_DISCHARGE) == 0U))
        return PL_AETHER_INVALID_SNAPSHOT;
    if ((snapshot->valid_metrics & PL_AETHER_METRIC_BATTERY_DISCHARGE) != 0U &&
        (snapshot->flags & PL_AETHER_FLAG_DISCHARGE_POWER_VALID) == 0U)
        return PL_AETHER_INVALID_SNAPSHOT;
    if ((snapshot->valid_metrics & PL_AETHER_METRIC_PACKAGE_C10) != 0U &&
        snapshot->package_c10_basis_points > 10000U)
        return PL_AETHER_INVALID_SNAPSHOT;
    if ((snapshot->valid_metrics & PL_AETHER_METRIC_CORE_C6) != 0U &&
        snapshot->core_c6_basis_points > 10000U)
        return PL_AETHER_INVALID_SNAPSHOT;
    if ((snapshot->valid_metrics & PL_AETHER_METRIC_GPU_RC6) != 0U &&
        snapshot->gpu_rc6_basis_points > 10000U)
        return PL_AETHER_INVALID_SNAPSHOT;
    if ((snapshot->valid_metrics & PL_AETHER_METRIC_NVME_PS4) != 0U &&
        snapshot->nvme_ps4_basis_points > 10000U)
        return PL_AETHER_INVALID_SNAPSHOT;
    return PL_AETHER_OK;
}

#if defined(__linux__)
static int read_text_file(const char *path, char *buffer, size_t capacity) {
    FILE *file;
    size_t length;
    if (path == NULL || buffer == NULL || capacity < 2U) return 0;
    file = fopen(path, "r");
    if (file == NULL) return 0;
    if (fgets(buffer, (int)capacity, file) == NULL) {
        (void)fclose(file);
        return 0;
    }
    if (fclose(file) != 0) return 0;
    length = strcspn(buffer, "\r\n");
    buffer[length] = '\0';
    return length > 0U;
}

static int read_u64_file(const char *path, uint64_t *out) {
    char buffer[64];
    char *end = NULL;
    unsigned long long value;
    if (out == NULL || !read_text_file(path, buffer, sizeof buffer) ||
        buffer[0] == '-') return 0;
    errno = 0;
    value = strtoull(buffer, &end, 10);
    if (errno != 0 || end == buffer || *end != '\0') return 0;
    *out = (uint64_t)value;
    return 1;
}

static void collect_linux_power_supply(pl_aether_snapshot *out) {
    DIR *directory = opendir("/sys/class/power_supply");
    struct dirent *entry;
    if (directory == NULL) return;

    while ((entry = readdir(directory)) != NULL) {
        char path[512];
        char type[32];
        int written = snprintf(path, sizeof path,
                               "/sys/class/power_supply/%s/type", entry->d_name);
        if (written < 0 || (size_t)written >= sizeof path ||
            !read_text_file(path, type, sizeof type))
            continue;

        if (strcmp(type, "Mains") == 0 || strcmp(type, "USB") == 0 ||
            strcmp(type, "USB_C") == 0) {
            uint64_t online = 0U;
            written = snprintf(path, sizeof path,
                               "/sys/class/power_supply/%s/online", entry->d_name);
            if (written >= 0 && (size_t)written < sizeof path &&
                read_u64_file(path, &online) && online == 1U)
                out->flags |= PL_AETHER_FLAG_AC_ONLINE;
            continue;
        }

        if (strcmp(type, "Battery") == 0) {
            char status[32];
            uint64_t value = 0U;
            out->flags |= PL_AETHER_FLAG_BATTERY_PRESENT;

            written = snprintf(path, sizeof path,
                               "/sys/class/power_supply/%s/capacity", entry->d_name);
            if (written >= 0 && (size_t)written < sizeof path &&
                read_u64_file(path, &value) && value <= 100U) {
                out->battery_percent = (uint32_t)value;
                out->flags |= PL_AETHER_FLAG_BATTERY_PERCENT_VALID;
            }

            written = snprintf(path, sizeof path,
                               "/sys/class/power_supply/%s/status", entry->d_name);
            if (written >= 0 && (size_t)written < sizeof path &&
                read_text_file(path, status, sizeof status) &&
                strcmp(status, "Discharging") == 0) {
                out->flags |= PL_AETHER_FLAG_ON_BATTERY;
                written = snprintf(path, sizeof path,
                                   "/sys/class/power_supply/%s/power_now",
                                   entry->d_name);
                if (written >= 0 && (size_t)written < sizeof path &&
                    read_u64_file(path, &value)) {
                    out->power_battery_discharge_uw = value;
                    out->flags |= PL_AETHER_FLAG_DISCHARGE_POWER_VALID;
                    out->valid_metrics |= PL_AETHER_METRIC_BATTERY_DISCHARGE;
                }
            }
        }
    }
    (void)closedir(directory);

    if ((out->flags & PL_AETHER_FLAG_AC_ONLINE) != 0U) {
        out->flags &= ~(PL_AETHER_FLAG_ON_BATTERY |
                        PL_AETHER_FLAG_DISCHARGE_POWER_VALID);
        out->valid_metrics &= ~PL_AETHER_METRIC_BATTERY_DISCHARGE;
        out->power_battery_discharge_uw = 0U;
    }
}
#endif

pl_aether_status pl_aether_power_collect(pl_aether_snapshot *out) {
    if (out == NULL) return PL_AETHER_INVALID_ARGUMENT;
    memset(out, 0, sizeof(*out));
    out->abi_version = PL_AETHER_ABI_VERSION;
    out->struct_size = (uint32_t)sizeof(*out);
    out->battery_percent = UINT32_MAX;
    out->sample_monotonic_ns = monotonic_now_ns();
    if (out->sample_monotonic_ns == 0U) return PL_AETHER_IO_ERROR;

#if defined(_WIN32)
    {
        SYSTEM_POWER_STATUS power;
        DWORD processors;
        if (!GetSystemPowerStatus(&power)) return PL_AETHER_IO_ERROR;
        if ((power.BatteryFlag & BATTERY_FLAG_NO_BATTERY) == 0U &&
            power.BatteryFlag != 255U)
            out->flags |= PL_AETHER_FLAG_BATTERY_PRESENT;
        if (power.BatteryLifePercent != 255U &&
            (out->flags & PL_AETHER_FLAG_BATTERY_PRESENT) != 0U) {
            out->battery_percent = (uint32_t)power.BatteryLifePercent;
            out->flags |= PL_AETHER_FLAG_BATTERY_PERCENT_VALID;
        }
        if (power.ACLineStatus == 1U)
            out->flags |= PL_AETHER_FLAG_AC_ONLINE;
        else if (power.ACLineStatus == 0U &&
                 (out->flags & PL_AETHER_FLAG_BATTERY_PRESENT) != 0U)
            out->flags |= PL_AETHER_FLAG_ON_BATTERY;
        processors = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
        if (processors != 0U) {
            out->online_cpu_count = (uint32_t)processors;
            out->flags |= PL_AETHER_FLAG_CPU_COUNT_VALID;
        }
    }
    return pl_aether_snapshot_validate(out);
#elif defined(__linux__)
    {
        long processors = sysconf(_SC_NPROCESSORS_ONLN);
        if (processors > 0 && (uint64_t)processors <= UINT32_MAX) {
            out->online_cpu_count = (uint32_t)processors;
            out->flags |= PL_AETHER_FLAG_CPU_COUNT_VALID;
        }
        collect_linux_power_supply(out);
    }
    return pl_aether_snapshot_validate(out);
#else
    return PL_AETHER_UNSUPPORTED;
#endif
}

pl_aether_status pl_aether_policy_evaluate(
    const pl_aether_snapshot *snapshot,
    const pl_aether_context *context,
    pl_aether_decision *decision
) {
    pl_aether_status status;
    if (context == NULL || decision == NULL) return PL_AETHER_INVALID_ARGUMENT;
    status = pl_aether_snapshot_validate(snapshot);
    if (status != PL_AETHER_OK) return status;
    if ((context->flags & ~AETHER_KNOWN_CONTEXT_FLAGS) != 0U ||
        (unsigned)context->thermal_state > (unsigned)PL_AETHER_THERMAL_CRITICAL)
        return PL_AETHER_INVALID_CONTEXT;

    decision->profile = PL_AETHER_PROFILE_BALANCED;
    decision->tier = PL_AETHER_TIER_INTERACTIVE;
    decision->wake_window_ms = 16U;
    decision->background_quantum_ms = 0U;
    decision->flags = 0U;

    if ((context->flags & (PL_AETHER_CONTEXT_INTERACTIVE |
                           PL_AETHER_CONTEXT_AUDIO_ACTIVE |
                           PL_AETHER_CONTEXT_REALTIME_NETWORK)) != 0U ||
        context->input_idle_ms < 500U ||
        context->p95_input_latency_us > PL_AETHER_INTERACTIVE_LATENCY_US) {
        decision->profile = context->thermal_state == PL_AETHER_THERMAL_CRITICAL
            ? PL_AETHER_PROFILE_QUIET : PL_AETHER_PROFILE_BALANCED;
    } else if (context->thermal_state == PL_AETHER_THERMAL_CRITICAL) {
        decision->profile = PL_AETHER_PROFILE_QUIET;
        decision->tier = PL_AETHER_TIER_BACKGROUND_ACTIVE;
        decision->wake_window_ms = 50U;
        decision->background_quantum_ms = 50U;
        decision->flags = PL_AETHER_DECISION_BATCH_BACKGROUND;
    } else if ((context->flags & PL_AETHER_CONTEXT_PERFORMANCE_REQUESTED) != 0U ||
               (snapshot->flags & PL_AETHER_FLAG_AC_ONLINE) != 0U) {
        decision->profile = (context->flags &
            PL_AETHER_CONTEXT_PERFORMANCE_REQUESTED) != 0U
                ? PL_AETHER_PROFILE_PERFORMANCE
                : PL_AETHER_PROFILE_BALANCED;
    } else if ((snapshot->flags & PL_AETHER_FLAG_ON_BATTERY) != 0U) {
        decision->profile = context->predicted_idle_ms >= 2000U
            ? PL_AETHER_PROFILE_ULTRA_SURVIVAL
            : PL_AETHER_PROFILE_ECO_2X;
        decision->tier = PL_AETHER_TIER_BACKGROUND_QUANTIZED;
        decision->wake_window_ms = context->predicted_idle_ms >= 2000U ? 200U : 50U;
        decision->background_quantum_ms = 200U;
        decision->flags = PL_AETHER_DECISION_BATCH_BACKGROUND |
                          PL_AETHER_DECISION_CURRENT_THREAD_PLACEMENT;
    }
    return PL_AETHER_OK;
}

int pl_aether_place_current_thread(
    uint32_t processor_group,
    uint32_t logical_processor,
    pl_tr_affinity_lease *lease
) {
    return pl_tr_affinity_apply_current(processor_group, logical_processor, lease);
}

int pl_aether_restore_current_thread(pl_tr_affinity_lease *lease) {
    return pl_tr_affinity_restore_current(lease);
}

const char *pl_aether_status_name(pl_aether_status status) {
    switch (status) {
    case PL_AETHER_OK: return "ok";
    case PL_AETHER_INVALID_ARGUMENT: return "invalid_argument";
    case PL_AETHER_INVALID_ABI: return "invalid_abi";
    case PL_AETHER_INVALID_SNAPSHOT: return "invalid_snapshot";
    case PL_AETHER_INVALID_CONTEXT: return "invalid_context";
    case PL_AETHER_UNSUPPORTED: return "unsupported";
    case PL_AETHER_IO_ERROR: return "io_error";
    case PL_AETHER_PLACEMENT_ERROR: return "placement_error";
    default: return "unknown";
    }
}

const char *pl_aether_profile_name(pl_aether_profile profile) {
    switch (profile) {
    case PL_AETHER_PROFILE_BALANCED: return "balanced";
    case PL_AETHER_PROFILE_ECO_2X: return "eco_2x";
    case PL_AETHER_PROFILE_ULTRA_SURVIVAL: return "ultra_survival";
    case PL_AETHER_PROFILE_PERFORMANCE: return "performance";
    case PL_AETHER_PROFILE_QUIET: return "quiet";
    default: return "unknown";
    }
}

const char *pl_aether_tier_name(pl_aether_tier tier) {
    switch (tier) {
    case PL_AETHER_TIER_INTERACTIVE: return "interactive";
    case PL_AETHER_TIER_BACKGROUND_ACTIVE: return "background_active";
    case PL_AETHER_TIER_BACKGROUND_QUANTIZED: return "background_quantized";
    default: return "unknown";
    }
}
