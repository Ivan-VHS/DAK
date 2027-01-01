#include "benchmark_regression.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void require(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "FAILED: %s\n", message);
        exit(EXIT_FAILURE);
    }
}

static pl_benchmark_stats stats(double median, double mad) {
    pl_benchmark_stats value = {0};
    value.sample_count = 5u;
    value.median = median;
    value.median_absolute_deviation = mad;
    return value;
}

static void test_regression_and_improvement(void) {
    const pl_benchmark_stats baseline = stats(10.0, 0.05);
    const pl_benchmark_stats slower = stats(12.0, 0.05);
    const pl_benchmark_stats faster = stats(8.0, 0.05);
    pl_benchmark_regression_report report;

    require(pl_benchmark_regression_assess(&baseline, &slower, 1.0, &report) == 0,
            "slower samples must produce a report");
    require(report.change == PL_BENCHMARK_CHANGE_REGRESSED,
            "higher median latency must be a regression");
    require(fabs(report.change_percent - 20.0) < 1e-9,
            "latency delta must be expressed as a percentage");

    require(pl_benchmark_regression_assess(&baseline, &faster, 1.0, &report) == 0,
            "faster samples must produce a report");
    require(report.change == PL_BENCHMARK_CHANGE_IMPROVED,
            "lower median latency must be an improvement");
}

static void test_noise_aware_stability(void) {
    const pl_benchmark_stats baseline = stats(10.0, 0.05);
    const pl_benchmark_stats close = stats(10.05, 0.05);
    pl_benchmark_regression_report report;

    require(pl_benchmark_regression_assess(&baseline, &close, 1.0, &report) == 0,
            "small changes must be measurable");
    require(report.change == PL_BENCHMARK_CHANGE_STABLE,
            "changes inside the declared noise threshold must remain stable");
    require(report.decision_threshold_percent >= 1.0,
            "noise threshold must never be lower than the caller floor");
}

static void test_zero_baseline_and_invalid_input(void) {
    const pl_benchmark_stats zero = stats(0.0, 0.0);
    const pl_benchmark_stats current = stats(3.0, 0.0);
    pl_benchmark_regression_report report = {0};

    require(pl_benchmark_regression_assess(&zero, &current, 1.0, &report) == 0,
            "zero baseline must return an explicit inconclusive result");
    require(report.change == PL_BENCHMARK_CHANGE_INCONCLUSIVE,
            "zero baseline must not produce a false percentage verdict");

    report.change = PL_BENCHMARK_CHANGE_IMPROVED;
    require(pl_benchmark_regression_assess(&current, &current, 0.0, &report) == -1,
            "invalid threshold must be rejected");
    require(report.change == PL_BENCHMARK_CHANGE_IMPROVED,
            "failed analysis must leave the caller output unchanged");
}

int main(void) {
    test_regression_and_improvement();
    test_noise_aware_stability();
    test_zero_baseline_and_invalid_input();
    puts("Pytyliki benchmark regression tests passed.");
    return EXIT_SUCCESS;
}
