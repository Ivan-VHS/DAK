#include "hardware_qualification.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_CPU_ITERATIONS UINT64_C(5000000)
#define DEFAULT_MEMORY_MIB 8u
#define DEFAULT_MEMORY_PASSES 2u

static int parse_unsigned(const char *text, uint64_t maximum,
                          uint64_t *out_value)
{
    char *end = NULL;
    unsigned long long parsed;

    if (text == NULL || text[0] == '\0' || text[0] == '-') {
        return 0;
    }

    errno = 0;
    parsed = strtoull(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' ||
        (uint64_t)parsed > maximum) {
        return 0;
    }

    *out_value = (uint64_t)parsed;
    return 1;
}

static void print_json_string(const char *value)
{
    const unsigned char *cursor =
        (const unsigned char *)(value != NULL ? value : "");

    putchar('"');
    while (*cursor != 0u) {
        const unsigned char ch = *cursor++;
        switch (ch) {
        case '"': fputs("\\\"", stdout); break;
        case '\\': fputs("\\\\", stdout); break;
        case '\b': fputs("\\b", stdout); break;
        case '\f': fputs("\\f", stdout); break;
        case '\n': fputs("\\n", stdout); break;
        case '\r': fputs("\\r", stdout); break;
        case '\t': fputs("\\t", stdout); break;
        default:
            if (ch < 0x20u) {
                printf("\\u%04x", (unsigned)ch);
            } else {
                putchar((int)ch);
            }
            break;
        }
    }
    putchar('"');
}

static void print_json(const pl_hwq_config *config,
                       const pl_hwq_result *result)
{
    printf("{\"schema\":\"pytyliki.hardware-qualification.v1\",");
    printf("\"status\":");
    print_json_string(pl_hwq_status_name(result->status));

    printf(",\"profile\":{\"architecture\":");
    print_json_string(result->profile.architecture);
    printf(",\"cpu\":");
    print_json_string(result->profile.base.model);
    printf(",\"vendor\":");
    print_json_string(result->profile.base.vendor);
    printf(",\"logical_processors\":%u", result->profile.base.logical_cpus);
    printf(",\"physical_memory_mib\":%" PRIu64,
           result->profile.physical_memory_mib);
    printf(",\"available_memory_mib\":%" PRIu64,
           result->profile.available_memory_mib);
    printf(",\"isa\":{\"sse2\":%s,\"avx\":%s,\"avx2\":%s,"
           "\"avx512f\":%s,\"aes\":%s}}",
           result->profile.sse2 ? "true" : "false",
           result->profile.avx ? "true" : "false",
           result->profile.avx2 ? "true" : "false",
           result->profile.avx512f ? "true" : "false",
           result->profile.aes ? "true" : "false");

    printf(",\"workload\":{\"cpu_iterations\":%" PRIu64,
           config->cpu_iterations);
    printf(",\"requested_memory_mib\":%u,\"memory_passes\":%u",
           config->memory_mib, config->memory_passes);
    printf(",\"integer_ms\":%.3f,\"memory_benchmark_ms\":%.3f,"
           "\"matrix_ms\":%.3f,\"checksum\":\"%016" PRIx64 "\","
           "\"integrity_ok\":%s}",
           result->benchmark.integer_ms, result->benchmark.memory_ms,
           result->benchmark.matrix_ms, result->benchmark.checksum,
           result->benchmark.integrity_ok ? "true" : "false");

    printf(",\"memory_readback\":{\"allocated_bytes\":%" PRIu64,
           result->memory_bytes_allocated);
    printf(",\"verified_bytes\":%" PRIu64
           ",\"passes_completed\":%u,\"elapsed_ms\":%.3f,"
           "\"checksum\":\"%016" PRIx64 "\"",
           result->memory_bytes_verified, result->memory_passes_completed,
           result->memory_elapsed_ms, result->memory_checksum);
    if (result->memory_mismatch_offset == UINT64_MAX) {
        printf(",\"mismatch_offset\":null}");
    } else {
        printf(",\"mismatch_offset\":%" PRIu64 "}",
               result->memory_mismatch_offset);
    }

    printf(",\"affinity\":{\"requested\":%s,\"applied\":%s,"
           "\"restored\":%s,\"logical_cpu\":",
           result->affinity_requested ? "true" : "false",
           result->affinity_applied ? "true" : "false",
           result->affinity_restored ? "true" : "false");
    if (result->affinity_requested) {
        printf("%u}", result->logical_cpu);
    } else {
        printf("null}");
    }

    printf(",\"effects\":{\"host_cpu_workload_completed\":%s,"
           "\"heap_memory_test_started\":%s,"
           "\"heap_memory_readback_completed\":%s,"
           "\"persistent_host_settings_changed\":false,"
           "\"mmio_dma_firmware_msr_voltage_frequency_writes\":false}}\n",
           result->benchmark.integrity_ok ? "true" : "false",
           result->memory_bytes_allocated != 0u ? "true" : "false",
           result->memory_passes_completed == config->memory_passes ? "true" : "false");
}

static void print_usage(const char *program)
{
    printf("Usage: %s [--iterations N] [--memory-mib N] [--passes N] "
           "[--pin-cpu N] [--json]\n", program);
    puts("Runs bounded CPU and process-owned memory write/readback workloads.");
    puts("--pin-cpu temporarily pins only this thread; its prior affinity is restored.");
    puts("No firmware, MSR, voltage, frequency, MMIO, DMA or device writes are made.");
}

int main(int argc, char **argv)
{
    pl_hwq_config config = {
        DEFAULT_CPU_ITERATIONS,
        DEFAULT_MEMORY_MIB,
        DEFAULT_MEMORY_PASSES,
        0,
        0u
    };
    pl_hwq_result result;

    for (int index = 1; index < argc; ++index) {
        uint64_t parsed = 0u;

        if (strcmp(argv[index], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        if (strcmp(argv[index], "--json") == 0) {
            continue;
        }
        if (strcmp(argv[index], "--iterations") == 0 ||
            strcmp(argv[index], "--memory-mib") == 0 ||
            strcmp(argv[index], "--passes") == 0 ||
            strcmp(argv[index], "--pin-cpu") == 0) {
            const char *option = argv[index++];
            if (index >= argc) {
                fprintf(stderr, "Missing value for %s\n", option);
                return 2;
            }

            if (strcmp(option, "--iterations") == 0) {
                if (!parse_unsigned(argv[index], PL_HWQ_MAX_ITERATIONS, &parsed) ||
                    parsed == 0u) {
                    fputs("Invalid --iterations value\n", stderr);
                    return 2;
                }
                config.cpu_iterations = parsed;
            } else if (strcmp(option, "--memory-mib") == 0) {
                if (!parse_unsigned(argv[index], PL_HWQ_MAX_MEMORY_MIB, &parsed) ||
                    parsed == 0u) {
                    fputs("Invalid --memory-mib value\n", stderr);
                    return 2;
                }
                config.memory_mib = (unsigned)parsed;
            } else if (strcmp(option, "--passes") == 0) {
                if (!parse_unsigned(argv[index], PL_HWQ_MAX_MEMORY_PASSES, &parsed) ||
                    parsed == 0u) {
                    fputs("Invalid --passes value\n", stderr);
                    return 2;
                }
                config.memory_passes = (unsigned)parsed;
            } else {
                if (!parse_unsigned(argv[index], UINT32_MAX, &parsed)) {
                    fputs("Invalid --pin-cpu value\n", stderr);
                    return 2;
                }
                config.pin_current_thread = 1;
                config.logical_cpu = (uint32_t)parsed;
            }
            continue;
        }

        fprintf(stderr, "Unknown option: %s\n", argv[index]);
        print_usage(argv[0]);
        return 2;
    }

    (void)pl_hwq_run(&config, &result);
    print_json(&config, &result);
    return result.status == PL_HWQ_OK ? 0 : 1;
}
