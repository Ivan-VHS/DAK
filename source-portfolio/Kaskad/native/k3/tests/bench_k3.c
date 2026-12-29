#include "kaskad/k3.h"

#include <inttypes.h>
#include <stdio.h>
#include <time.h>

static double seconds_between(clock_t start, clock_t finish) {
    return (double)(finish - start) / (double)CLOCKS_PER_SEC;
}

int main(void) {
    static const char *word =
        "10k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k";
    const size_t parse_iterations = 100000U;
    const size_t format_iterations = 100000U;
    const size_t add_iterations = 100000U;
    const size_t multiply_iterations = 10000U;
    k3_value left, right, result;
    k3_error error;
    char output[K3_MAX_GROUPS * 4U + 3U];
    size_t required = 0U;
    volatile uint64_t checksum = 0U;

    if (k3_parse(word, &left, &error) != K3_OK ||
        k3_parse("50k0k1", &right, &error) != K3_OK) {
        fprintf(stderr, "benchmark setup failed: %s\n", error.message);
        return 1;
    }

    clock_t start = clock();
    for (size_t index = 0U; index < parse_iterations; ++index) {
        if (k3_parse(word, &result, &error) != K3_OK) return 2;
        checksum += result.groups[index % result.length];
    }
    double parse_seconds = seconds_between(start, clock());

    start = clock();
    for (size_t index = 0U; index < format_iterations; ++index) {
        if (k3_format(&left, output, sizeof output, &required, &error) != K3_OK) return 3;
        checksum += (uint64_t)output[index % (required - 1U)];
    }
    double format_seconds = seconds_between(start, clock());

    start = clock();
    for (size_t index = 0U; index < add_iterations; ++index) {
        if (k3_add(&left, &right, &result, &error) != K3_OK) return 4;
        checksum += result.groups[index % result.length];
    }
    double add_seconds = seconds_between(start, clock());

    start = clock();
    for (size_t index = 0U; index < multiply_iterations; ++index) {
        if (k3_multiply(&left, &left, &result, &error) != K3_OK) return 5;
        checksum += result.groups[index % result.length];
    }
    double multiply_seconds = seconds_between(start, clock());

    printf("K3 native baseline (CPU clock; fixed test vector)\n");
    printf("parse:    %.0f ops/s (%zu operations)\n",
           parse_seconds > 0.0 ? (double)parse_iterations / parse_seconds : 0.0,
           parse_iterations);
    printf("format:   %.0f ops/s (%zu operations)\n",
           format_seconds > 0.0 ? (double)format_iterations / format_seconds : 0.0,
           format_iterations);
    printf("add:      %.0f ops/s (%zu operations)\n",
           add_seconds > 0.0 ? (double)add_iterations / add_seconds : 0.0,
           add_iterations);
    printf("multiply: %.0f ops/s (%zu operations)\n",
           multiply_seconds > 0.0 ? (double)multiply_iterations / multiply_seconds : 0.0,
           multiply_iterations);
    printf("checksum: %" PRIu64 "\n", checksum);
    return 0;
}
