/* Canonical measurement engine: statistical analysis, regression assessment and trace ledger. */

#include "benchmark_stats.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static int compare_double(const void *left, const void *right) {
    const double a = *(const double *)left;
    const double b = *(const double *)right;
    return (a > b) - (a < b);
}

static double percentile_nearest_rank(const double *sorted, size_t count, double percentile) {
    size_t rank = (size_t)ceil(percentile * (double)count);
    if (rank == 0u) rank = 1u;
    if (rank > count) rank = count;
    return sorted[rank - 1u];
}

static double median_of_sorted(const double *sorted, size_t count) {
    const size_t middle = count / 2u;
    if ((count & 1u) != 0u) return sorted[middle];
    return sorted[middle - 1u] / 2.0 + sorted[middle] / 2.0;
}

int pl_benchmark_stats_analyze(
    const double *samples,
    size_t count,
    pl_benchmark_stats *out
) {
    double *sorted;
    double *deviations;
    pl_benchmark_stats result = {0};
    double mean = 0.0;
    double sum_squares = 0.0;
    size_t index;

    if (samples == NULL || out == NULL || count == 0u ||
        count > PL_BENCHMARK_MAX_SAMPLES) {
        return -1;
    }

    for (index = 0u; index < count; ++index) {
        if (!isfinite(samples[index]) || samples[index] < 0.0) return -1;
    }

    sorted = (double *)malloc(count * sizeof(*sorted));
    deviations = (double *)malloc(count * sizeof(*deviations));
    if (sorted == NULL || deviations == NULL) {
        free(sorted);
        free(deviations);
        return -1;
    }

    memcpy(sorted, samples, count * sizeof(*sorted));
    qsort(sorted, count, sizeof(*sorted), compare_double);

    for (index = 0u; index < count; ++index) {
        const double delta = samples[index] - mean;
        mean += delta / (double)(index + 1u);
        sum_squares += delta * (samples[index] - mean);
    }

    memset(&result, 0, sizeof(result));
    result.sample_count = count;
    result.minimum = sorted[0];
    result.maximum = sorted[count - 1u];
    result.mean = mean;
    result.median = median_of_sorted(sorted, count);
    result.p90 = percentile_nearest_rank(sorted, count, 0.90);
    result.p95 = percentile_nearest_rank(sorted, count, 0.95);
    result.p99 = percentile_nearest_rank(sorted, count, 0.99);
    result.sample_standard_deviation = count > 1u
        ? sqrt(sum_squares / (double)(count - 1u)) : 0.0;
    result.coefficient_of_variation = mean > 0.0
        ? result.sample_standard_deviation / mean : 0.0;

    for (index = 0u; index < count; ++index) {
        deviations[index] = fabs(samples[index] - result.median);
    }
    qsort(deviations, count, sizeof(*deviations), compare_double);
    result.median_absolute_deviation = median_of_sorted(deviations, count);

    if (!isfinite(result.mean) ||
        !isfinite(result.sample_standard_deviation) ||
        !isfinite(result.coefficient_of_variation) ||
        !isfinite(result.median_absolute_deviation)) {
        free(deviations);
        free(sorted);
        return -1;
    }
    *out = result;
    free(deviations);
    free(sorted);
    return 0;
}

#include "benchmark_regression.h"

#include <math.h>

static int valid_stats(const pl_benchmark_stats *stats) {
    return stats != NULL &&
        stats->sample_count > 0u &&
        isfinite(stats->median) && stats->median >= 0.0 &&
        isfinite(stats->median_absolute_deviation) &&
        stats->median_absolute_deviation >= 0.0;
}

int pl_benchmark_regression_assess(
    const pl_benchmark_stats *baseline,
    const pl_benchmark_stats *current,
    double minimum_change_percent,
    pl_benchmark_regression_report *out
) {
    pl_benchmark_regression_report report;
    double relative_change;
    double noise;
    double threshold;

    if (!valid_stats(baseline) || !valid_stats(current) || out == NULL ||
        !isfinite(minimum_change_percent) ||
        minimum_change_percent <= 0.0 || minimum_change_percent > 50.0) {
        return -1;
    }

    report.baseline_median = baseline->median;
    report.current_median = current->median;
    report.change_percent = 0.0;
    report.noise_floor_percent = 0.0;
    report.decision_threshold_percent = minimum_change_percent;
    report.change = PL_BENCHMARK_CHANGE_INCONCLUSIVE;

    /* A zero baseline has no meaningful relative latency denominator. */
    if (baseline->median == 0.0) {
        *out = report;
        return 0;
    }

    relative_change = (current->median - baseline->median) / baseline->median;
    noise = (fmax(
        baseline->median_absolute_deviation,
        current->median_absolute_deviation
    ) / baseline->median) * 148.26;
    threshold = fmax(minimum_change_percent, noise * 2.0);

    if (!isfinite(relative_change) || !isfinite(noise) || !isfinite(threshold)) {
        return -1;
    }

    report.change_percent = relative_change * 100.0;
    report.noise_floor_percent = noise;
    report.decision_threshold_percent = threshold;

    if (fabs(report.change_percent) <= threshold) {
        report.change = PL_BENCHMARK_CHANGE_STABLE;
    } else if (report.change_percent < 0.0) {
        report.change = PL_BENCHMARK_CHANGE_IMPROVED;
    } else {
        report.change = PL_BENCHMARK_CHANGE_REGRESSED;
    }

    if (!isfinite(report.change_percent)) return -1;
    *out = report;
    return 0;
}

#include "trace_ledger.h"

#include <string.h>

static int same_identity(const pl_trace_record *left, const pl_trace_record *right) {
    return strcmp(left->metric_key, right->metric_key) == 0 &&
        strcmp(left->unit, right->unit) == 0 &&
        strcmp(left->context_key, right->context_key) == 0 &&
        strcmp(left->source_sha256, right->source_sha256) == 0 &&
        left->window_start_epoch == right->window_start_epoch &&
        left->window_end_epoch == right->window_end_epoch &&
        left->quality == right->quality;
}

pl_trace_ledger_status pl_trace_ledger_init(
    pl_trace_ledger *ledger,
    pl_trace_ledger_entry *storage,
    size_t capacity
) {
    if (ledger == NULL || storage == NULL || capacity == 0u ||
        capacity > PL_TRACE_LEDGER_MAX_RECORDS) return PL_TRACE_LEDGER_INVALID_ARGUMENT;
    ledger->entries = storage;
    ledger->length = 0u;
    ledger->capacity = capacity;
    ledger->next_sequence = 1u;
    return PL_TRACE_LEDGER_OK;
}

pl_trace_ledger_status pl_trace_ledger_append(
    pl_trace_ledger *ledger,
    const pl_trace_record *record,
    uint64_t *assigned_sequence
) {
    size_t index;
    pl_trace_ledger_entry *entry;
    if (assigned_sequence != NULL) *assigned_sequence = 0u;
    if (ledger == NULL || ledger->entries == NULL || ledger->capacity == 0u ||
        ledger->capacity > PL_TRACE_LEDGER_MAX_RECORDS ||
        ledger->length > ledger->capacity || ledger->next_sequence == 0u) {
        return PL_TRACE_LEDGER_INVALID_ARGUMENT;
    }
    if (pl_trace_validate(record) != 0) return PL_TRACE_LEDGER_INVALID_RECORD;
    for (index = 0u; index < ledger->length; ++index) {
        const pl_trace_record *existing = &ledger->entries[index].measurement;
        if (same_identity(existing, record)) {
            if (existing->value == record->value &&
                existing->absolute_uncertainty == record->absolute_uncertainty &&
                existing->sample_count == record->sample_count) {
                return PL_TRACE_LEDGER_DUPLICATE;
            }
            return PL_TRACE_LEDGER_CONFLICT;
        }
    }
    if (ledger->length == ledger->capacity || ledger->next_sequence == UINT64_MAX)
        return PL_TRACE_LEDGER_LIMIT;
    entry = &ledger->entries[ledger->length];
    entry->sequence = ledger->next_sequence;
    entry->measurement = *record;
    if (assigned_sequence != NULL) *assigned_sequence = entry->sequence;
    ++ledger->length;
    ++ledger->next_sequence;
    return PL_TRACE_LEDGER_OK;
}

pl_trace_ledger_status pl_trace_ledger_read(
    const pl_trace_ledger *ledger,
    size_t index,
    pl_trace_ledger_entry *out_entry
) {
    if (ledger == NULL || ledger->entries == NULL || out_entry == NULL ||
        ledger->length > ledger->capacity || ledger->capacity > PL_TRACE_LEDGER_MAX_RECORDS) {
        return PL_TRACE_LEDGER_INVALID_ARGUMENT;
    }
    if (index >= ledger->length) return PL_TRACE_LEDGER_NOT_FOUND;
    *out_entry = ledger->entries[index];
    return PL_TRACE_LEDGER_OK;
}

int pl_trace_ledger_compare_latest(
    const pl_trace_ledger *ledger,
    const char *metric_key,
    const char *context_key,
    pl_trace_comparison *out_comparison
) {
    const pl_trace_record *latest = NULL;
    const pl_trace_record *previous = NULL;
    size_t index;
    if (ledger == NULL || ledger->entries == NULL || metric_key == NULL ||
        context_key == NULL || out_comparison == NULL ||
        ledger->length > ledger->capacity || ledger->capacity > PL_TRACE_LEDGER_MAX_RECORDS ||
        metric_key[0] == '\0' || context_key[0] == '\0') return -1;

    for (index = ledger->length; index > 0u; --index) {
        const pl_trace_record *record = &ledger->entries[index - 1u].measurement;
        if (strcmp(record->metric_key, metric_key) == 0 &&
            strcmp(record->context_key, context_key) == 0) {
            if (latest == NULL) latest = record;
            else { previous = record; break; }
        }
    }
    if (latest == NULL || previous == NULL) return 0;
    return pl_trace_compare(previous, latest, out_comparison);
}

const char *pl_trace_ledger_status_name(pl_trace_ledger_status status) {
    switch (status) {
        case PL_TRACE_LEDGER_OK: return "ok";
        case PL_TRACE_LEDGER_INVALID_ARGUMENT: return "invalid argument";
        case PL_TRACE_LEDGER_INVALID_RECORD: return "invalid trace record";
        case PL_TRACE_LEDGER_DUPLICATE: return "duplicate trace record";
        case PL_TRACE_LEDGER_CONFLICT: return "conflicting trace record identity";
        case PL_TRACE_LEDGER_LIMIT: return "trace ledger limit reached";
        case PL_TRACE_LEDGER_NOT_FOUND: return "trace record not found";
        default: return "unknown trace ledger status";
    }
}
