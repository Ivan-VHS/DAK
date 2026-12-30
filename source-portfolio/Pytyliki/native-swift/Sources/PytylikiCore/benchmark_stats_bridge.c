#include "pytyliki_benchmark_bridge.h"
#include "../../../src/benchmark_stats.h"

/* Compile the canonical C11 implementation into this optional Swift package target. */
#include "../../../src/benchmark_stats.c"

int pytyliki_benchmark_analyze(const double *samples, size_t count, PytylikiBenchmarkStats *out)
{
    pl_benchmark_stats native;
    if (out == NULL) return -1;
    if (pl_benchmark_stats_analyze(samples, count, &native) != 0) return -1;
    out->sample_count = native.sample_count;
    out->minimum = native.minimum; out->maximum = native.maximum; out->mean = native.mean;
    out->median = native.median; out->p90 = native.p90; out->p95 = native.p95; out->p99 = native.p99;
    out->sample_standard_deviation = native.sample_standard_deviation;
    out->coefficient_of_variation = native.coefficient_of_variation;
    out->median_absolute_deviation = native.median_absolute_deviation;
    return 0;
}