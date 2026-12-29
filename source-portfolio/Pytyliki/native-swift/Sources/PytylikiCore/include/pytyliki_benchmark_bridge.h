#ifndef PYTYLIKI_BENCHMARK_BRIDGE_H
#define PYTYLIKI_BENCHMARK_BRIDGE_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    size_t sample_count;
    double minimum, maximum, mean, median, p90, p95, p99;
    double sample_standard_deviation, coefficient_of_variation, median_absolute_deviation;
} PytylikiBenchmarkStats;
/* Calls the repository's C11 benchmark_stats implementation. */
int pytyliki_benchmark_analyze(const double *samples, size_t count, PytylikiBenchmarkStats *out_stats);
#ifdef __cplusplus
}
#endif
#endif