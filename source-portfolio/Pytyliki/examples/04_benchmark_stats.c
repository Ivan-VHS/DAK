/*
 * Purpose: summarize fixed timing samples without starting a workload.
 * Build/run: cmake --build build --target pytyliki-example-benchmark-stats
 * Expected marker: PYTYLIKI_EXAMPLE_BENCHMARK_STATS:PASS
 */
#include "benchmark_stats.h"

#include <math.h>
#include <stdio.h>

int main(void) {
    const double samples[5] = {1.0, 2.0, 3.0, 4.0, 5.0};
    pl_benchmark_stats stats;

    if (pl_benchmark_stats_analyze(samples, 5u, &stats) != 0) {
        fputs("benchmark statistics rejected valid samples\n", stderr);
        return 1;
    }

    if (stats.sample_count != 5u || fabs(stats.mean - 3.0) > 1e-12 ||
        fabs(stats.median - 3.0) > 1e-12 || fabs(stats.p95 - 5.0) > 1e-12 ||
        fabs(stats.median_absolute_deviation - 1.0) > 1e-12) {
        fputs("benchmark statistics did not match the expected sample summary\n", stderr);
        return 1;
    }

    printf("count=%zu mean=%.1f median=%.1f p95=%.1f mad=%.1f\n",
           stats.sample_count, stats.mean, stats.median, stats.p95,
           stats.median_absolute_deviation);
    puts("PYTYLIKI_EXAMPLE_BENCHMARK_STATS:PASS");
    return 0;
}
