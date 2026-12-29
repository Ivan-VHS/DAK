#ifndef PYTYLIKI_BENCHMARK_REGRESSION_H
#define PYTYLIKI_BENCHMARK_REGRESSION_H

#include "benchmark_stats.h"

typedef enum {
    PL_BENCHMARK_CHANGE_INCONCLUSIVE = 0,
    PL_BENCHMARK_CHANGE_STABLE = 1,
    PL_BENCHMARK_CHANGE_IMPROVED = 2,
    PL_BENCHMARK_CHANGE_REGRESSED = 3
} pl_benchmark_change;

typedef struct {
    pl_benchmark_change change;
    double baseline_median;
    double current_median;
    double change_percent;
    double noise_floor_percent;
    double decision_threshold_percent;
} pl_benchmark_regression_report;

/*
 * Compare two already-collected benchmark summaries.
 * Positive change_percent means slower execution; negative means faster.
 * The decision threshold is the larger of the caller's minimum threshold
 * and twice a robust MAD-based noise estimate. No workload is executed.
 * Returns -1 for invalid or numerically unrepresentable input and leaves
 * out unchanged; returns 0 when a report is published.
 */
int pl_benchmark_regression_assess(
    const pl_benchmark_stats *baseline,
    const pl_benchmark_stats *current,
    double minimum_change_percent,
    pl_benchmark_regression_report *out
);

#endif
