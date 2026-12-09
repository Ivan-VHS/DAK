#include "resource_governor.h"

#include <limits.h>

#define METRIC_MASK ((uint32_t)((1U << 7) - 1U))
#define SUBSYSTEM_MASK ((uint32_t)((1U << 9) - 1U))

static int valid_bps(uint16_t value) { return value <= 10000U; }

void dak_resource_config_default(DakResourceConfig *c)
{
    if (c == NULL) return;
    c->memory_min_bps = 200U; c->memory_low_bps = 500U; c->memory_high_bps = 1000U;
    c->memory_psi_some_bps = 500U; c->memory_psi_full_bps = 100U;
    c->cpu_warn_bps = 8500U; c->cpu_critical_bps = 9700U; c->cpu_psi_some_bps = 500U;
    c->io_psi_some_bps = 500U; c->io_psi_full_bps = 100U;
    c->thermal_margin_millicelsius = 5000U;
    c->battery_warn_percent = 20U; c->battery_critical_percent = 10U;
}

static int config_valid(const DakResourceConfig *c)
{
    return c != NULL && c->memory_min_bps > 0U &&
        c->memory_min_bps < c->memory_low_bps &&
        c->memory_low_bps < c->memory_high_bps &&
        c->memory_high_bps < 10000U &&
        valid_bps(c->memory_psi_some_bps) && valid_bps(c->memory_psi_full_bps) &&
        valid_bps(c->cpu_warn_bps) && valid_bps(c->cpu_critical_bps) &&
        valid_bps(c->cpu_psi_some_bps) && valid_bps(c->io_psi_some_bps) &&
        valid_bps(c->io_psi_full_bps) &&
        c->memory_psi_full_bps <= c->memory_psi_some_bps &&
        c->io_psi_full_bps <= c->io_psi_some_bps &&
        c->cpu_warn_bps < c->cpu_critical_bps &&
        c->battery_critical_percent < c->battery_warn_percent &&
        c->battery_warn_percent <= 100U;
}

static void clear_decision(DakResourceDecision *d)
{
    d->sequence = 0U; d->observed_at_ns = 0U; d->actions = 0U;
    d->memory_min_bytes = 0U; d->memory_low_bytes = 0U; d->memory_high_bytes = 0U;
    d->unavailable_subsystems = 0U;
    d->memory = DAK_RESOURCE_UNKNOWN; d->cpu = DAK_RESOURCE_UNKNOWN;
    d->io = DAK_RESOURCE_UNKNOWN; d->thermal = DAK_RESOURCE_UNKNOWN;
    d->power = DAK_RESOURCE_UNKNOWN;
}

static void copy_decision(DakResourceDecision *d, const DakResourceDecision *s)
{
    d->sequence = s->sequence; d->observed_at_ns = s->observed_at_ns;
    d->actions = s->actions; d->memory_min_bytes = s->memory_min_bytes;
    d->memory_low_bytes = s->memory_low_bytes; d->memory_high_bytes = s->memory_high_bytes;
    d->unavailable_subsystems = s->unavailable_subsystems;
    d->memory = s->memory; d->cpu = s->cpu; d->io = s->io;
    d->thermal = s->thermal; d->power = s->power;
}

static uint64_t watermark(uint64_t total, uint16_t bps)
{
    uint64_t n = (total / 10000U) * (uint64_t)bps +
        ((total % 10000U) * (uint64_t)bps) / 10000U;
    if (n == 0U && total >= DAK_RESOURCE_PAGE_SIZE) n = DAK_RESOURCE_PAGE_SIZE;
    if (n > UINT64_MAX - (DAK_RESOURCE_PAGE_SIZE - 1U)) return total;
    n = (n + DAK_RESOURCE_PAGE_SIZE - 1U) & ~(DAK_RESOURCE_PAGE_SIZE - 1U);
    return n > total ? total : n;
}

static int sample_valid(const DakResourceSample *s)
{
    if (s == NULL || (s->metrics_present & ~METRIC_MASK) != 0U ||
        (s->known_subsystems & ~SUBSYSTEM_MASK) != 0U ||
        (s->present_subsystems & ~s->known_subsystems) != 0U) return 0;
    if ((s->metrics_present & DAK_METRIC_MEMORY_CAPACITY) != 0U &&
        s->memory_total_bytes == 0U) return 0;
    if ((s->metrics_present & DAK_METRIC_MEMORY_AVAILABLE) != 0U &&
        ((s->metrics_present & DAK_METRIC_MEMORY_CAPACITY) == 0U ||
         s->memory_available_bytes > s->memory_total_bytes)) return 0;
    if ((s->metrics_present & DAK_METRIC_MEMORY_PSI) != 0U &&
        (!valid_bps(s->memory_psi_some_bps) || !valid_bps(s->memory_psi_full_bps) ||
         s->memory_psi_full_bps > s->memory_psi_some_bps)) return 0;
    if ((s->metrics_present & DAK_METRIC_CPU) != 0U &&
        (s->online_cpu_count == 0U || !valid_bps(s->cpu_utilization_bps) ||
         !valid_bps(s->cpu_psi_some_bps))) return 0;
    if ((s->metrics_present & DAK_METRIC_IO_PSI) != 0U &&
        (!valid_bps(s->io_psi_some_bps) || !valid_bps(s->io_psi_full_bps) ||
         s->io_psi_full_bps > s->io_psi_some_bps)) return 0;
    if ((s->metrics_present & DAK_METRIC_THERMAL) != 0U &&
        s->thermal_limit_millicelsius <= 0) return 0;
    if ((s->metrics_present & DAK_METRIC_BATTERY) != 0U &&
        s->battery_percent > 100U) return 0;
    return 1;
}

DakResourceStatus dak_resource_governor_init(
    DakResourceGovernor *g, const DakResourceConfig *config)
{
    DakResourceConfig defaults;
    const DakResourceConfig *c = config;
    if (g == NULL) return DAK_RESOURCE_INVALID_ARGUMENT;
    if (c == NULL) { dak_resource_config_default(&defaults); c = &defaults; }
    if (!config_valid(c)) return DAK_RESOURCE_INVALID_CONFIG;

    g->config.memory_min_bps = c->memory_min_bps;
    g->config.memory_low_bps = c->memory_low_bps;
    g->config.memory_high_bps = c->memory_high_bps;
    g->config.memory_psi_some_bps = c->memory_psi_some_bps;
    g->config.memory_psi_full_bps = c->memory_psi_full_bps;
    g->config.cpu_warn_bps = c->cpu_warn_bps;
    g->config.cpu_critical_bps = c->cpu_critical_bps;
    g->config.cpu_psi_some_bps = c->cpu_psi_some_bps;
    g->config.io_psi_some_bps = c->io_psi_some_bps;
    g->config.io_psi_full_bps = c->io_psi_full_bps;
    g->config.thermal_margin_millicelsius = c->thermal_margin_millicelsius;
    g->config.battery_warn_percent = c->battery_warn_percent;
    g->config.battery_critical_percent = c->battery_critical_percent;
    clear_decision(&g->current);
    g->sequence = 0U; g->last_observed_at_ns = 0U;
    g->event_next = 0U; g->event_count = 0U; g->has_monotonic_sample = 0U;
    return DAK_RESOURCE_OK;
}

static void raise(DakResourceLevel *level, DakResourceLevel candidate)
{ if (candidate > *level) *level = candidate; }

static void evaluate_memory(const DakResourceGovernor *g,
    const DakResourceSample *s, DakResourceDecision *d)
{
    if ((s->metrics_present & DAK_METRIC_MEMORY_CAPACITY) != 0U) {
        d->memory_min_bytes = watermark(s->memory_total_bytes, g->config.memory_min_bps);
        d->memory_low_bytes = watermark(s->memory_total_bytes, g->config.memory_low_bps);
        d->memory_high_bytes = watermark(s->memory_total_bytes, g->config.memory_high_bps);
    }
    if ((s->metrics_present & DAK_METRIC_MEMORY_AVAILABLE) != 0U) {
        if (s->memory_available_bytes < d->memory_min_bytes) d->memory = DAK_RESOURCE_EMERGENCY;
        else if (s->memory_available_bytes < d->memory_low_bytes) d->memory = DAK_RESOURCE_CRITICAL;
        else if (s->memory_available_bytes < d->memory_high_bytes) d->memory = DAK_RESOURCE_ELEVATED;
        else d->memory = DAK_RESOURCE_NORMAL;
    }
    if ((s->metrics_present & DAK_METRIC_MEMORY_PSI) != 0U) {
        if (s->memory_psi_full_bps >= g->config.memory_psi_full_bps)
            raise(&d->memory, DAK_RESOURCE_CRITICAL);
        else if (s->memory_psi_some_bps >= g->config.memory_psi_some_bps)
            raise(&d->memory, DAK_RESOURCE_ELEVATED);
        else if (d->memory == DAK_RESOURCE_UNKNOWN) d->memory = DAK_RESOURCE_NORMAL;
    }
    if (d->memory == DAK_RESOURCE_ELEVATED)
        d->actions |= DAK_ACTION_RECLAIM_CLEAN_CACHE;
    else if (d->memory == DAK_RESOURCE_CRITICAL)
        d->actions |= DAK_ACTION_RECLAIM_CLEAN_CACHE | DAK_ACTION_COMPRESS_COLD_PAGES |
            DAK_ACTION_THROTTLE_BACKGROUND;
    else if (d->memory == DAK_RESOURCE_EMERGENCY)
        d->actions |= DAK_ACTION_RECLAIM_CLEAN_CACHE | DAK_ACTION_COMPRESS_COLD_PAGES |
            DAK_ACTION_THROTTLE_BACKGROUND | DAK_ACTION_CONTAIN_NONCRITICAL;
}

static void evaluate_cpu(const DakResourceGovernor *g,
    const DakResourceSample *s, DakResourceDecision *d)
{
    uint64_t queue_limit;
    if ((s->metrics_present & DAK_METRIC_CPU) == 0U) return;
    queue_limit = (uint64_t)s->online_cpu_count * 2U;
    d->cpu = DAK_RESOURCE_NORMAL;
    if (s->cpu_utilization_bps >= g->config.cpu_critical_bps ||
        (uint64_t)s->runnable_threads > queue_limit * 2U)
        d->cpu = DAK_RESOURCE_CRITICAL;
    else if (s->cpu_utilization_bps >= g->config.cpu_warn_bps ||
        s->cpu_psi_some_bps >= g->config.cpu_psi_some_bps ||
        (uint64_t)s->runnable_threads > queue_limit)
        d->cpu = DAK_RESOURCE_ELEVATED;
    if (d->cpu >= DAK_RESOURCE_ELEVATED)
        d->actions |= DAK_ACTION_DEFER_BACKGROUND | DAK_ACTION_REDUCE_TELEMETRY;
    if (d->cpu >= DAK_RESOURCE_CRITICAL) d->actions |= DAK_ACTION_LIMIT_CPU_BUDGET;
}

static void evaluate_io(const DakResourceGovernor *g,
    const DakResourceSample *s, DakResourceDecision *d)
{
    if ((s->metrics_present & DAK_METRIC_IO_PSI) == 0U) return;
    d->io = DAK_RESOURCE_NORMAL;
    if (s->io_psi_full_bps >= g->config.io_psi_full_bps) d->io = DAK_RESOURCE_CRITICAL;
    else if (s->io_psi_some_bps >= g->config.io_psi_some_bps) d->io = DAK_RESOURCE_ELEVATED;
    if (d->io >= DAK_RESOURCE_ELEVATED)
        d->actions |= DAK_ACTION_BATCH_STORAGE_WRITES | DAK_ACTION_PROTECT_INTERACTIVE_READS;
    if (d->io >= DAK_RESOURCE_CRITICAL)
        d->actions |= DAK_ACTION_IO_BACKPRESSURE | DAK_ACTION_REDUCE_TELEMETRY;
}

static void evaluate_thermal_power(const DakResourceGovernor *g,
    const DakResourceSample *s, DakResourceDecision *d)
{
    if ((s->metrics_present & DAK_METRIC_THERMAL) != 0U) {
        const int64_t t = s->temperature_millicelsius;
        const int64_t limit = s->thermal_limit_millicelsius;
        d->thermal = t >= limit ? DAK_RESOURCE_EMERGENCY :
            (t >= limit - (int64_t)g->config.thermal_margin_millicelsius ?
             DAK_RESOURCE_ELEVATED : DAK_RESOURCE_NORMAL);
        if (d->thermal >= DAK_RESOURCE_ELEVATED) d->actions |= DAK_ACTION_THERMAL_THROTTLE;
        if (d->thermal >= DAK_RESOURCE_CRITICAL) d->actions |= DAK_ACTION_STOP_NONCRITICAL_BURSTS;
    }
    if ((s->metrics_present & DAK_METRIC_BATTERY) != 0U) {
        d->power = s->battery_percent <= g->config.battery_critical_percent ?
            DAK_RESOURCE_CRITICAL :
            (s->battery_percent <= g->config.battery_warn_percent ?
             DAK_RESOURCE_ELEVATED : DAK_RESOURCE_NORMAL);
        if (d->power >= DAK_RESOURCE_ELEVATED)
            d->actions |= DAK_ACTION_DEFER_BACKGROUND | DAK_ACTION_COALESCE_TIMERS |
                DAK_ACTION_PREFER_EFFICIENT_POWER;
        if (d->power >= DAK_RESOURCE_CRITICAL) d->actions |= DAK_ACTION_LOW_POWER_PROFILE;
    }
}

static void evaluate_missing(const DakResourceSample *s, DakResourceDecision *d)
{
    const uint32_t absent = s->known_subsystems & ~s->present_subsystems;
    d->unavailable_subsystems = absent;
    if ((absent & DAK_SUBSYSTEM_STORAGE) != 0U)
        d->actions |= DAK_ACTION_BOUNDED_RAM_LOGS | DAK_ACTION_NO_DISK_WRITEBACK;
    if ((absent & DAK_SUBSYSTEM_NETWORK) != 0U)
        d->actions |= DAK_ACTION_LOCAL_IPC_ONLY | DAK_ACTION_STORE_AND_FORWARD;
    if ((absent & DAK_SUBSYSTEM_DISPLAY) != 0U) d->actions |= DAK_ACTION_HEADLESS;
    if ((absent & DAK_SUBSYSTEM_GPU) != 0U &&
        (s->present_subsystems & DAK_SUBSYSTEM_DISPLAY) != 0U)
        d->actions |= DAK_ACTION_SOFTWARE_RENDER;
    if ((absent & DAK_SUBSYSTEM_SWAP) != 0U)
        d->actions |= DAK_ACTION_NO_SWAP_PAGEOUT | DAK_ACTION_EARLY_CONTAINMENT;
    if ((absent & DAK_SUBSYSTEM_RTC) != 0U) {
        if ((s->present_subsystems & DAK_SUBSYSTEM_MONOTONIC_CLOCK) != 0U)
            d->actions |= DAK_ACTION_MONOTONIC_DEADLINES;
        else d->actions |= DAK_ACTION_DEFER_WALLCLOCK_TASKS;
    }
    if ((absent & DAK_SUBSYSTEM_SERVICE_SUPERVISOR) != 0U)
        d->actions |= DAK_ACTION_ON_DEMAND_SERVICES;
    if ((absent & DAK_SUBSYSTEM_HARDWARE_VIRTUALIZATION) != 0U)
        d->actions |= DAK_ACTION_SOFTWARE_ISOLATION;
}

static void record_event(DakResourceGovernor *g, const DakResourceDecision *d)
{
    DakResourceEvent *e = &g->events[g->event_next];
    e->sequence = d->sequence; e->observed_at_ns = d->observed_at_ns;
    e->actions = d->actions; e->unavailable_subsystems = d->unavailable_subsystems;
    e->memory = d->memory; e->cpu = d->cpu; e->io = d->io;
    e->thermal = d->thermal; e->power = d->power;
    g->event_next = (g->event_next + 1U) % DAK_RESOURCE_EVENT_CAPACITY;
    if (g->event_count < DAK_RESOURCE_EVENT_CAPACITY) ++g->event_count;
}

DakResourceStatus dak_resource_governor_evaluate(
    DakResourceGovernor *g, const DakResourceSample *s, DakResourceDecision *out)
{
    DakResourceDecision d;
    if (g == NULL || out == NULL) return DAK_RESOURCE_INVALID_ARGUMENT;
    if (!sample_valid(s)) return DAK_RESOURCE_INVALID_SAMPLE;
    if (g->sequence == UINT64_MAX) return DAK_RESOURCE_SEQUENCE_EXHAUSTED;
    if (s->observed_at_ns != 0U && g->has_monotonic_sample != 0U &&
        s->observed_at_ns < g->last_observed_at_ns) return DAK_RESOURCE_TIME_REGRESSION;

    clear_decision(&d); d.sequence = g->sequence + 1U; d.observed_at_ns = s->observed_at_ns;
    evaluate_memory(g, s, &d); evaluate_cpu(g, s, &d);
    evaluate_io(g, s, &d); evaluate_thermal_power(g, s, &d); evaluate_missing(s, &d);
    g->sequence = d.sequence;
    if (s->observed_at_ns != 0U) {
        g->last_observed_at_ns = s->observed_at_ns; g->has_monotonic_sample = 1U;
    }
    copy_decision(&g->current, &d); record_event(g, &d); copy_decision(out, &d);
    return DAK_RESOURCE_OK;
}

int dak_resource_governor_read_event(
    const DakResourceGovernor *g, size_t newest_first, DakResourceEvent *out)
{
    size_t i;
    const DakResourceEvent *e;
    if (g == NULL || out == NULL || newest_first >= g->event_count) return 0;
    i = (g->event_next + DAK_RESOURCE_EVENT_CAPACITY - 1U - newest_first) %
        DAK_RESOURCE_EVENT_CAPACITY;
    e = &g->events[i];
    out->sequence = e->sequence; out->observed_at_ns = e->observed_at_ns;
    out->actions = e->actions; out->unavailable_subsystems = e->unavailable_subsystems;
    out->memory = e->memory; out->cpu = e->cpu; out->io = e->io;
    out->thermal = e->thermal; out->power = e->power;
    return 1;
}

const char *dak_resource_status_name(DakResourceStatus s)
{
    switch (s) {
    case DAK_RESOURCE_OK: return "ok";
    case DAK_RESOURCE_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_RESOURCE_INVALID_CONFIG: return "invalid-config";
    case DAK_RESOURCE_INVALID_SAMPLE: return "invalid-sample";
    case DAK_RESOURCE_TIME_REGRESSION: return "time-regression";
    case DAK_RESOURCE_SEQUENCE_EXHAUSTED: return "sequence-exhausted";
    default: return "invalid-status";
    }
}
