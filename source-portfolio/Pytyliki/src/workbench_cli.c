#include "processor.h"
#include "project_path_policy.h"

#include <errno.h>
#include <inttypes.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WORKBENCH_DEFAULT_REPEAT 3u
#define WORKBENCH_DEFAULT_WIDTH 1440u
#define WORKBENCH_MAX_REPEAT 10u
#define WORKBENCH_ITERATIONS UINT64_C(10000000)
#define WORKBENCH_MEMORY_MIB 8u
#define WORKBENCH_MEMORY_PASSES 2u

static void print_json_string(const char *value)
{
    const unsigned char *cursor = (const unsigned char *)(value != NULL ? value : "");
    putchar('"');
    while (*cursor != 0u) {
        const unsigned char ch = *cursor++;
        switch (ch) {
        case '"': fputs("\\\"", stdout); break;
        case '\\': fputs("\\\\", stdout); break;
        case '\b': fputs("\\b", stdout); break;
        case '\f': fputs("\\f", stdout); break;
        case '\n': fputs("\n", stdout); break;
        case '\r': fputs("\\r", stdout); break;
        case '\t': fputs("\\t", stdout); break;
        default:
            if (ch < 0x20u) printf("\\u%04x", (unsigned)ch);
            else putchar((int)ch);
            break;
        }
    }
    putchar('"');
}

static void print_bool(unsigned value)
{
    fputs(value != 0u ? "true" : "false", stdout);
}

static int print_error_json(const char *code, const char *phase, const char *message)
{
    fputs("{\"schema\":\"pytyliki.report.v1\",\"ok\":false,\"error\":{\"code\":", stdout);
    print_json_string(code);
    fputs(",\"phase\":", stdout);
    print_json_string(phase);
    fputs(",\"message\":", stdout);
    print_json_string(message);
    fputs("}}\n", stdout);
    return ferror(stdout) ? 1 : 2;
}

static int print_profile_json(void)
{
    pl_processor_snapshot snapshot;
    if (pl_processor_scan(&snapshot) != 0) {
        return print_error_json("PYT-E0108", "profile", "processor profile scan failed");
    }

    fputs("{\"schema\":\"pytyliki.report.v1\",\"profile\":{\"architecture\":", stdout);
    print_json_string(snapshot.architecture);
    fputs(",\"cpu\":", stdout);
    print_json_string(snapshot.base.model);
    fputs(",\"vendor\":", stdout);
    print_json_string(snapshot.base.vendor);
    printf(",\"logical_processors\":%u,\"family\":%u,\"model_id\":%u"
           ",\"physical_memory_mib\":%" PRIu64 ",\"available_memory_mib\":%" PRIu64
           ",\"isa\":{\"sse2\":",
           snapshot.base.logical_cpus, snapshot.base.family, snapshot.base.model_id,
           snapshot.physical_memory_mib, snapshot.available_memory_mib);
    print_bool(snapshot.sse2);
    fputs(",\"sse4_2\":", stdout);
    print_bool(snapshot.sse42);
    fputs(",\"avx_hardware\":", stdout);
    print_bool(snapshot.avx_hw);
    fputs(",\"osxsave\":", stdout);
    print_bool(snapshot.osxsave);
    fputs(",\"avx_usable\":", stdout);
    print_bool(snapshot.avx);
    fputs(",\"avx2_usable\":", stdout);
    print_bool(snapshot.avx2);
    fputs(",\"avx512f_usable\":", stdout);
    print_bool(snapshot.avx512f);
    fputs(",\"aes\":", stdout);
    print_bool(snapshot.aes);
    fputs(",\"fma_usable\":", stdout);
    print_bool(snapshot.fma);
    fputs(",\"virtualization\":", stdout);
    print_bool(snapshot.virtualization);
    fputs("},\"thread_affinity\":", stdout);
    print_thread_affinity_json();
    fputs("}}\n", stdout);
    return ferror(stdout) ? 1 : 0;
}

static int print_shell_layout_json(uint32_t viewport_width)
{
    pl_workspace_layout layout;
    if (pl_workspace_layout_compute(viewport_width, &layout) != 0) {
        fprintf(stderr, "viewport width must be at least 520 pixels: %u\n",
                (unsigned)viewport_width);
        return 2;
    }

    printf("{\"schema\":\"pytyliki.workspace-layout.v1\","
           "\"viewport_width\":%u,"
           "\"navigation\":{\"visible\":",
           (unsigned)viewport_width);
    print_bool(layout.navigation_visible);
    printf(",\"width\":%u},\"workspace\":{\"width\":%u},"
           "\"inspector\":{\"visible\":",
           (unsigned)layout.navigation_width,
           (unsigned)layout.workspace_width);
    print_bool(layout.inspector_visible);
    printf(",\"width\":%u}}\n", (unsigned)layout.inspector_width);
    return ferror(stdout) ? 1 : 0;
}

static int run_suite(unsigned repeat)
{
    pl_suite_result results[WORKBENCH_MAX_REPEAT];
    pl_suite_result warmup;
    pl_tr_affinity_lease lease;
    unsigned index;
    int affinity_applied = 0;
    int run_status = 1;

    pl_tr_affinity_lease_init(&lease);
    if (affinity_requested) {
        const pl_processor_control_status admitted =
            pl_processor_control_operation_admit(PL_PROCESSOR_OP_SET_AFFINITY, 1, 1);
        if (admitted != PL_PROCESSOR_CONTROL_OK) {
            fprintf(stderr, "thread affinity request rejected: %s\n",
                    pl_processor_control_status_name(admitted));
            return 1;
        }
        if (pl_tr_affinity_preview(affinity_group, affinity_cpu) != 0) {
            fputs("requested processor is outside the calling thread's allowed CPU set\n", stderr);
            return 1;
        }
        if (pl_tr_affinity_apply_current(affinity_group, affinity_cpu, &lease) != 0) {
            fputs("operating system refused the scoped thread-affinity request\n", stderr);
            return 1;
        }
        affinity_applied = 1;
    }

    if (pl_processor_benchmark_suite(WORKBENCH_ITERATIONS,
                                     WORKBENCH_MEMORY_MIB,
                                     WORKBENCH_MEMORY_PASSES,
                                     &warmup) != 0) {
        return print_error_json("PYT-E0109", "benchmark", "processor benchmark warm-up failed");
    }

    for (index = 0u; index < repeat; ++index) {
        if (pl_processor_benchmark_suite(WORKBENCH_ITERATIONS,
                                         WORKBENCH_MEMORY_MIB,
                                         WORKBENCH_MEMORY_PASSES,
                                         &results[index]) != 0) {
            return print_error_json("PYT-E0109", "benchmark", "processor benchmark run failed");
        }
        if (!results[index].integrity_ok) {
            return print_error_json("PYT-E0109", "integrity", "processor benchmark run failed its integrity check");
        }
    }
    run_status = 0;

cleanup:
    if (affinity_applied && pl_tr_affinity_restore_current(&lease) != 0) {
        fputs("critical: could not restore the benchmark thread's previous CPU affinity\n", stderr);
        run_status = 1;
    }
    if (run_status != 0) return 1;

    fputs("{\"schema\":\"pytyliki.report.v1\",\"suite\":{\"repeat\":", stdout);
    printf("%u,\"measured_runs\":%u,\"warmup_runs\":1,\"iterations\":%" PRIu64
           ",\"memory_mib\":%u,\"memory_passes\":%u,\"measurements\":[",
           repeat, repeat, WORKBENCH_ITERATIONS,
           WORKBENCH_MEMORY_MIB, WORKBENCH_MEMORY_PASSES);

    for (index = 0u; index < repeat; ++index) {
        const pl_suite_result *result = &results[index];
        if (index != 0u) putchar(',');
        printf("{\"run\":%u,\"integer_ms\":%.6f,\"memory_ms\":%.6f,"
               "\"matrix_ms\":%.6f,\"checksum\":\"%016" PRIx64
               "\",\"integrity_ok\":",
               index + 1u, result->integer_ms, result->memory_ms,
               result->matrix_ms, result->checksum);
        print_bool((unsigned)(result->integrity_ok != 0));
        putchar('}');
    }

    fputs("],\"integrity_ok\":true,\"thread_affinity\":", stdout);
    if (affinity_requested) {
        fputs("{\"requested\":true,\"applied\":true,\"group\":", stdout);
        printf("%u,\"logical_processor\":%u,\"restored\":true,"
               "\"scope\":\"calling benchmark thread only\"}",
               affinity_group, affinity_cpu);
    } else {
        fputs("{\"requested\":false,\"applied\":false,"
              "\"scope\":\"calling benchmark thread only\"}", stdout);
    }
    fputs("}}\n", stdout);
    return ferror(stdout) ? 1 : 0;
}

static int parse_max_rows(const char *text, uint64_t *value)
{
    char *end = NULL;
    unsigned long long parsed;

    if (text == NULL || text[0] == '\0' || value == NULL) return -1;
    errno = 0;
    parsed = strtoull(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || parsed > 10000u) {
        return -1;
    }
    *value = (uint64_t)parsed;
    return 0;
}

static FILE *open_binary_readonly(const char *path)
{
#ifdef _MSC_VER
    FILE *stream = NULL;
    if (path == NULL || fopen_s(&stream, path, "rb") != 0) return NULL;
    return stream;
#else
    return path == NULL ? NULL : fopen(path, "rb");
#endif
}

static int compare_files(const char *left_path, const char *right_path,
                         uint64_t max_rows)
{
    FILE *left = NULL;
    FILE *right = NULL;
    pl_file_compare_result result = {0u, 0u, 0};
    int status = PL_FILE_COMPARE_OK;

    if (left_path == NULL || right_path == NULL ||
        strcmp(left_path, right_path) == 0) {
        fputs("file comparison requires two distinct input paths\n", stderr);
        return 2;
    }

    left = open_binary_readonly(left_path);
    if (left == NULL) {
        fprintf(stderr, "cannot open first input: %s\n", left_path);
        return 2;
    }
    right = open_binary_readonly(right_path);
    if (right == NULL) {
        fprintf(stderr, "cannot open second input: %s\n", right_path);
        (void)fclose(left);
        return 2;
    }

    status = pl_file_compare_stream(left, right, stdout, max_rows, &result);
    if (fclose(left) != 0 && status == PL_FILE_COMPARE_OK) {
        status = PL_FILE_COMPARE_IO_ERROR;
    }
    if (fclose(right) != 0 && status == PL_FILE_COMPARE_OK) {
        status = PL_FILE_COMPARE_IO_ERROR;
    }
    if (status != PL_FILE_COMPARE_OK) {
        fprintf(stderr, "file comparison failed (%d)\n", status);
        return 2;
    }

    printf("File integrity: %s | differing bytes: %" PRIu64
           " | rows shown: %" PRIu64 " | report capped: %s\n",
           result.differing_bytes == 0u ? "identical" : "different",
           result.differing_bytes, result.reported_bytes,
           result.truncated ? "yes" : "no");
    return ferror(stdout) ? 2 : 0;
}

static int inspect_file(const char *path)
{
    FILE *input;
    pl_file_inspection_report report = {0};
    int status;

    if (path == NULL || path[0] == '\0') {
        fputs("a file path is required\n", stderr);
        return 2;
    }

    input = open_binary_readonly(path);
    if (input == NULL) {
        fprintf(stderr, "cannot open file: %s\n", path);
        return 2;
    }

    status = pl_file_inspect_stream(input, &report);
    if (fclose(input) != 0 && status == PL_FILE_COMPARE_OK) {
        status = PL_FILE_COMPARE_IO_ERROR;
    }
    if (status != PL_FILE_COMPARE_OK) {
        fprintf(stderr, "file inspection failed (%d)\n", status);
        return 2;
    }

    printf("File signature: %s\n", pl_file_kind_name(report.kind));
    printf("Bytes: %" PRIu64 " | empty file: %s\n", report.bytes,
           report.bytes == 0u ? "yes" : "no");
    printf("BOM: %s\n", pl_file_bom_name(report.bom));
    printf("Line endings: CRLF=%" PRIu64 " LF=%" PRIu64 " CR=%" PRIu64 "\n",
           report.crlf_count, report.lf_only_count, report.cr_only_count);
    printf("NUL bytes: %" PRIu64 " | other control bytes: %" PRIu64 "\n",
           report.nul_bytes, report.control_bytes);
    return ferror(stdout) ? 2 : 0;
}

static int run_file_command(int argc, char **argv)
{
    const char *left_path = NULL;
    const char *right_path = NULL;
    uint64_t max_rows = UINT64_C(64);
    int index;

    if (argc < 2 || strcmp(argv[1], "--files") != 0) return -1;

    if (argc >= 3 && strcmp(argv[2], "inspect") == 0) {
        const char *path = NULL;
        for (index = 3; index < argc; ++index) {
            if (strcmp(argv[index], "--path") == 0 && index + 1 < argc) {
                path = argv[++index];
            } else {
                fprintf(stderr, "unknown file inspection option: %s\n", argv[index]);
                return 2;
            }
        }
        if (path == NULL) {
            fputs("Usage: pytyliki-workbench-cli --files inspect --path PATH\n", stderr);
            return 2;
        }
        return inspect_file(path);
    }

    if (argc < 3 || strcmp(argv[2], "compare") != 0) {
        fputs("Usage: pytyliki-workbench-cli --files compare --left PATH --right PATH [--max-rows N]\n"
              "       pytyliki-workbench-cli --files inspect --path PATH\n", stderr);
        return 2;
    }

    for (index = 3; index < argc; ++index) {
        if (strcmp(argv[index], "--left") == 0 && index + 1 < argc) {
            left_path = argv[++index];
        } else if (strcmp(argv[index], "--right") == 0 && index + 1 < argc) {
            right_path = argv[++index];
        } else if (strcmp(argv[index], "--max-rows") == 0 && index + 1 < argc) {
            if (parse_max_rows(argv[++index], &max_rows) != 0) {
                fputs("--max-rows must be an integer from 0 through 10000\n", stderr);
                return 2;
            }
        } else {
            fprintf(stderr, "unknown file integrity option: %s\n", argv[index]);
            return 2;
        }
    }

    if (left_path == NULL || right_path == NULL) {
        fputs("both --left and --right inputs are required\n", stderr);
        return 2;
    }
    return compare_files(left_path, right_path, max_rows);
}

static void print_usage(void)
{
    puts("Pytyliki Workbench native diagnostic CLI\n"
         "Usage:\n"
         "  pytyliki --profile --json\n"
         "  pytyliki --suite --repeat 1..10 --json\n"
         "  pytyliki --validate-path <repository-relative-path>\n"
         "  pytyliki --help\n"
         "\n"
         "File inspection and comparison are read-only. Processor profiles are read-only;\n"
         "the measurement suite uses bounded local CPU and memory workloads.");
}

int main(int argc, char **argv)
{
    unsigned repeat = WORKBENCH_DEFAULT_REPEAT;
    uint32_t affinity_group = 0u;
    uint32_t affinity_cpu = 0u;
    int profile_requested = 0;
    int suite_requested = 0;
    int shell_layout_requested = 0;
    uint32_t viewport_width = WORKBENCH_DEFAULT_WIDTH;
    int json_requested = 0;
    int path_validation_requested = 0;
    const char *path_to_validate = NULL;
    int index;

    (void)setlocale(LC_NUMERIC, "C");

    if (argc > 1 && strcmp(argv[1], "--files") == 0) {
        return run_file_command(argc, argv);
    }

    for (index = 1; index < argc; ++index) {
        if (strcmp(argv[index], "--validate-path") == 0 && index + 1 < argc) {
            ++path_validation_requested;
            path_to_validate = argv[++index];
        } else if (strcmp(argv[index], "--profile") == 0) {
            profile_requested = 1;
        } else if (strcmp(argv[index], "--suite") == 0) {
            suite_requested = 1;
        } else if (strcmp(argv[index], "--shell-layout") == 0) {
            shell_layout_requested = 1;
        } else if (strcmp(argv[index], "--width") == 0 && index + 1 < argc) {
            char *end = NULL;
            unsigned long parsed;
            errno = 0;
            parsed = strtoul(argv[++index], &end, 10);
            if (errno != 0 || end == argv[index] || *end != '\0' ||
                parsed < 520u || parsed > 16384u) {
                fputs("--width must be an integer from 520 through 16384\n", stderr);
                return 2;
            }
            viewport_width = (uint32_t)parsed;
        } else if (strcmp(argv[index], "--json") == 0) {
            json_requested = 1;
        } else if (strcmp(argv[index], "--repeat") == 0 && index + 1 < argc) {
            char *end = NULL;
            unsigned long parsed;
            errno = 0;
            parsed = strtoul(argv[++index], &end, 10);
            if (errno != 0 || end == argv[index] || *end != '\0' ||
                parsed < 1u || parsed > WORKBENCH_MAX_REPEAT) {
                return print_error_json("PYT-E0107", "arguments", "--repeat must be an integer from 1 through 10");
            }
            repeat = (unsigned)parsed;
        } else if (strcmp(argv[index], "--affinity-group") == 0 && index + 1 < argc) {
            if (parse_u32(argv[++index], &affinity_group) != 0) {
                fputs("--affinity-group must be an unsigned 32-bit integer\n", stderr);
                return 2;
            }
            affinity_group_set = 1;
        } else if (strcmp(argv[index], "--affinity-cpu") == 0 && index + 1 < argc) {
            if (parse_u32(argv[++index], &affinity_cpu) != 0) {
                fputs("--affinity-cpu must be an unsigned 32-bit integer\n", stderr);
                return 2;
            }
            affinity_cpu_set = 1;
        } else if (strcmp(argv[index], "--help") == 0) {
            print_usage();
            return 0;
        } else {
            return print_error_json("PYT-E0107", "arguments", "unknown or incomplete command-line option");
        }
    }

    if (path_validation_requested != 0) {
        pl_project_path_status path_status;

        if (path_validation_requested != 1 || profile_requested ||
            suite_requested || json_requested || repeat != WORKBENCH_DEFAULT_REPEAT) {
            fputs("--validate-path must be used on its own with exactly one path\n", stderr);
            return 2;
        }

        path_status = pl_project_path_validate(path_to_validate);
        if (path_status != PL_PROJECT_PATH_VALID) {
            fprintf(stderr, "repository-relative path rejected: %s\n",
                    pl_project_path_status_name(path_status));
            return 1;
        }

        puts("safe");
        return 0;
    }

    if (profile_requested == suite_requested) {
        return print_error_json("PYT-E0107", "arguments", "select exactly one of --profile or --suite");
    }
    if (!json_requested) {
        return print_error_json("PYT-E0107", "arguments", "the workbench CLI currently requires --json");
    }
    if (affinity_group_set != affinity_cpu_set) {
        fputs("--affinity-group and --affinity-cpu must be supplied together\n", stderr);
        return 2;
    }
    if (affinity_group_set && !suite_requested) {
        fputs("thread affinity can only be requested for --suite\n", stderr);
        return 2;
    }

    if (profile_requested) return print_profile_json();
    return run_suite(repeat, affinity_group_set, affinity_group, affinity_cpu);
}
