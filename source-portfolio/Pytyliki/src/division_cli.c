#include "division_cli.h"

#include "core.h"
#include "division.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PL_DIVISION_CLI_MAX_WORKERS 64u

static int parse_i64(const char *text, int64_t *out) {
    char *end = NULL;
    long long value;
    if (text == NULL || text[0] == '\0' || out == NULL ||
        text[0] == '+' || text[0] == ' ') return -1;
    errno = 0;
    value = strtoll(text, &end, 10);
    if (errno == ERANGE || end == text || end == NULL || *end != '\0' ||
        value < INT64_MIN || value > INT64_MAX) return -1;
    *out = (int64_t)value;
    return 0;
}

static int parse_u64(const char *text, uint64_t *out) {
    const unsigned char *cursor = (const unsigned char *)text;
    uint64_t value = 0u;
    if (cursor == NULL || out == NULL || *cursor == '\0' || *cursor == '-') {
        return -1;
    }
    if (*cursor == '+') ++cursor;
    if (*cursor == '\0') return -1;
    for (; *cursor != '\0'; ++cursor) {
        uint64_t digit;
        if (*cursor < (unsigned char)'0' || *cursor > (unsigned char)'9')
            return -1;
        digit = (uint64_t)(*cursor - (unsigned char)'0');
        if (value > (UINT64_MAX - digit) / 10u) return -1;
        value = value * 10u + digit;
    }
    *out = value;
    return 0;
}

static int print_division(int64_t dividend, int64_t divisor) {
    pl_division_result result;
    if (pl_division_euclidean(dividend, divisor, &result) != 0) {
        fputs("Division rejected: zero divisor or signed 64-bit overflow.\n", stderr);
        return 2;
    }
    printf("Euclidean division: quotient=%" PRId64 " remainder=%" PRId64
           " exact=%s\n",
           result.quotient, result.remainder,
           result.remainder == 0 ? "yes" : "no");
    return 0;
}

static int parse_fraction(const char *text, double *out) {
    char *end = NULL;
    double value;
    if (text == NULL || text[0] == '\0' || out == NULL) return -1;
    errno = 0;
    value = strtod(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE ||
        !isfinite(value) || value < 0.0 || value > 1.0) {
        return -1;
    }
    *out = value;
    return 0;
}


static FILE *open_csv_file(const char *path) {
#if defined(_MSC_VER)
    FILE *file = NULL;
    if (path == NULL || fopen_s(&file, path, "wb") != 0) return NULL;
    return file;
#else
    if (path == NULL) return NULL;
    return fopen(path, "wb");
#endif
}

static int print_partition(
    uint64_t items,
    uint64_t available_workers,
    uint64_t minimum_grain,
    int show_stats,
    uint64_t alignment_items,
    double serial_fraction,
    const char *csv_path
) {
    pl_partition_plan plan;
    pl_partition_stats stats;
    uint64_t workers = 0u;
    FILE *csv = NULL;

    if (minimum_grain == 0u || available_workers == 0u ||
        alignment_items == 0u || (show_stats != 0 && show_stats != 1) ||
        !isfinite(serial_fraction) || serial_fraction < 0.0 ||
        serial_fraction > 1.0) {
        fputs("Partition request rejected: invalid worker, grain, alignment or statistics option.\n",
              stderr);
        return 2;
    }
    if (items == 0u) {
        puts("No work items: no partitions required.");
        if (csv_path != NULL) {
            csv = open_csv_file(csv_path);
            if (csv == NULL) {
                fprintf(stderr, "Could not open CSV report: %s\n", csv_path);
                return 1;
            }
            if (fputs("partition,offset,count\n", csv) < 0 || fclose(csv) != 0) {
                fprintf(stderr, "Could not finish CSV report: %s\n", csv_path);
                return 1;
            }
            printf("CSV report written: %s\n", csv_path);
        }
        return 0;
    }

    if (pl_division_recommend_workers(items, available_workers, minimum_grain,
                                      &workers) != 0 ||
        workers == 0u ||
        pl_partition_plan_create(items, workers, &plan) != 0) {
        fputs("Partition plan could not be created.\n", stderr);
        return 2;
    }
    if (pl_partition_plan_analyze(&plan, alignment_items, serial_fraction,
                                  &stats) != 0) {
        fputs("Partition statistics could not be calculated.\n", stderr);
        return 2;
    }

    if (csv_path != NULL) {
        csv = open_csv_file(csv_path);
        if (csv == NULL) {
            fprintf(stderr, "Could not open CSV report: %s\n", csv_path);
            return 1;
        }
        if (fputs("partition,offset,count\n", csv) < 0) {
            (void)fclose(csv);
            return 1;
        }
    }

    printf("Balanced partition plan: items=%" PRIu64
           " available-workers=%" PRIu64 " minimum-grain=%" PRIu64
           " recommended-workers=%" PRIu64 "\n",
           items, available_workers, minimum_grain, workers);
    for (uint64_t index = 0u; index < workers; ++index) {
        uint64_t offset = 0u;
        uint64_t count = 0u;
        if (pl_partition_plan_range(&plan, index, &offset, &count) != 0) {
            if (csv != NULL) (void)fclose(csv);
            fputs("Partition range validation failed.\n", stderr);
            return 1;
        }
        printf("  worker-%" PRIu64 ": offset=%" PRIu64 " count=%" PRIu64 "\n",
               index, offset, count);
        if (csv != NULL &&
            fprintf(csv, "%" PRIu64 ",%" PRIu64 ",%" PRIu64 "\n",
                    index, offset, count) < 0) {
            (void)fclose(csv);
            fprintf(stderr, "Could not write CSV report: %s\n", csv_path);
            return 1;
        }
    }

    if (csv != NULL) {
        if (fclose(csv) != 0) {
            fprintf(stderr, "Could not finish CSV report: %s\n", csv_path);
            return 1;
        }
    }
    if (show_stats != 0 || csv_path != NULL) {
        printf("Partition statistics: min=%" PRIu64 " max=%" PRIu64
               " imbalance-ratio=%.6f unaligned=%" PRIu64
               " tail-fraction=%.6f amdahl-speedup-bound=%.6f\n",
               stats.minimum_count, stats.maximum_count,
               stats.load_imbalance_ratio, stats.unaligned_partitions,
               stats.tail_fraction, stats.amdahl_speedup_bound);
    }
    if (csv_path != NULL) printf("CSV report written: %s\n", csv_path);
    puts("Planning only: no threads are spawned and CPU affinity is unchanged.");
    return 0;
}

/* Returns -1 for commands owned by the main CLI; otherwise returns an exit code. */
int pl_division_cli(int argc, char **argv) {
    const char *command;
    if (argc < 2 || argv == NULL || argv[1] == NULL) return -1;
    command = argv[1];

    if (strcmp(command, "--divide") == 0) {
        int64_t dividend, divisor;
        if (argc != 4 || parse_i64(argv[2], &dividend) != 0 ||
            parse_i64(argv[3], &divisor) != 0) {
            fputs("Usage: pytyliki --divide INTEGER INTEGER\n", stderr);
            return 2;
        }
        return print_division(dividend, divisor);
    }

    if (strcmp(command, "--partition") == 0) {
        uint64_t items, workers, grain = 1u, alignment = 64u;
        double serial_fraction = 0.0;
        const char *csv_path = NULL;
        int show_stats = 0;
        int index = 4;

        if (argc < 4 || parse_u64(argv[2], &items) != 0 ||
            parse_u64(argv[3], &workers) != 0) {
            fputs("Usage: pytyliki --partition ITEMS WORKERS [MIN_GRAIN] "
                  "[--partition-stats] [--alignment ITEMS] "
                  "[--serial-fraction 0..1] [--csv FILE]\n", stderr);
            return 2;
        }
        if (index < argc && argv[index][0] != '-' &&
            parse_u64(argv[index], &grain) == 0) {
            ++index;
        }
        while (index < argc) {
            if (strcmp(argv[index], "--partition-stats") == 0) {
                show_stats = 1;
                ++index;
            } else if (strcmp(argv[index], "--alignment") == 0 &&
                       index + 1 < argc) {
                if (parse_u64(argv[index + 1], &alignment) != 0 ||
                    alignment == 0u) return 2;
                index += 2;
            } else if (strcmp(argv[index], "--serial-fraction") == 0 &&
                       index + 1 < argc) {
                if (parse_fraction(argv[index + 1], &serial_fraction) != 0) {
                    fputs("Serial fraction must be between 0 and 1.\n", stderr);
                    return 2;
                }
                show_stats = 1;
                index += 2;
            } else if (strcmp(argv[index], "--csv") == 0 &&
                       index + 1 < argc) {
                csv_path = argv[index + 1];
                show_stats = 1;
                index += 2;
            } else {
                fprintf(stderr, "Unknown partition option: %s\n", argv[index]);
                return 2;
            }
        }
        return print_partition(items, workers, grain, show_stats,
                                alignment, serial_fraction, csv_path);
    }

    if (strcmp(command, "--partition-auto") == 0) {
        uint64_t items, grain = 256u;
        pl_cpu_info cpu;
        if ((argc != 3 && argc != 4) ||
            parse_u64(argv[2], &items) != 0 ||
            (argc == 4 && parse_u64(argv[3], &grain) != 0)) {
            fputs("Usage: pytyliki --partition-auto ITEMS [MIN_GRAIN]\n", stderr);
            return 2;
        }
        if (pl_cpu_profile(&cpu) != 0 || cpu.logical_cpus == 0u) {
            fputs("Could not determine available logical processors.\n", stderr);
            return 1;
        }
        return print_partition(items, cpu.logical_cpus, grain, 0, 64u, 0.0, NULL);
    }

    return -1;
}
