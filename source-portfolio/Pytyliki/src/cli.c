#include "core.h"
#include "errors.h"
#include "budget.h"
#include "division.h"
#include "division_cli.h"
#include "processor.h"
#include "improvement.h"
#include "hw_rules.h"
#include "processor_catalog.h"
#include "pipeline.h"
#include "policy.h"
#include "evolution.h"
#include "syntax_pie.h"
#include "berry_core.h"
#include "ironclad_systems.h"
#include "architecture_atlas.h"
#include "systems_accel.h"
#include "trimatrix_autoforge.h"
#include "embedded.h"
#include "json_output.h"
#include <stdio.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>


static void print_json_string(FILE *out, const char *value) {
    (void)pl_json_write_string(out, value);
}

static int compare_doubles(const void *left, const void *right) {
    const double a = *(const double *)left;
    const double b = *(const double *)right;
    return (a > b) - (a < b);
}

static double median_of(const double *values, size_t count) {
    double ordered[100];
    if (!values || count == 0u || count > 100u) return 0.0;
    memcpy(ordered, values, count * sizeof(*values));
    qsort(ordered, count, sizeof(*ordered), compare_doubles);
    return count % 2u
        ? ordered[count / 2u]
        : (ordered[count / 2u - 1u] + ordered[count / 2u]) * 0.5;
}

static void print_profile_json(FILE *out, const pl_processor_snapshot *snapshot) {
    fputs("\"profile\":{\"architecture\":", out);
    print_json_string(out, snapshot->architecture);
    fputs(",\"cpu\":", out);
    print_json_string(out, snapshot->base.model);
    fputs(",\"vendor\":", out);
    print_json_string(out, snapshot->base.vendor);
    fprintf(out,
        ",\"logical_processors\":%u,\"family\":%u,\"model_id\":%u,"
        "\"physical_memory_mib\":%llu,\"available_memory_mib\":%llu,"
        "\"isa\":{\"sse2\":%s,\"sse4_2\":%s,\"avx_hardware\":%s,"
        "\"osxsave\":%s,\"avx_usable\":%s,\"avx2_usable\":%s,"
        "\"avx512f_usable\":%s,\"aes\":%s,\"fma_usable\":%s,"
        "\"virtualization\":%s}}",
        snapshot->base.logical_cpus, snapshot->base.family, snapshot->base.model_id,
        (unsigned long long)snapshot->physical_memory_mib,
        (unsigned long long)snapshot->available_memory_mib,
        snapshot->sse2 ? "true" : "false",
        snapshot->sse42 ? "true" : "false",
        snapshot->avx_hw ? "true" : "false",
        snapshot->osxsave ? "true" : "false",
        snapshot->avx ? "true" : "false",
        snapshot->avx2 ? "true" : "false",
        snapshot->avx512f ? "true" : "false",
        snapshot->aes ? "true" : "false",
        snapshot->fma ? "true" : "false",
        snapshot->virtualization ? "true" : "false");
}

static void print_suite_json(FILE *out, const pl_suite_result *runs,
                             unsigned repeat, unsigned warmup_count) {
    double integer_ms[100], memory_ms[100], matrix_ms[100];
    double integer_sum = 0.0, memory_sum = 0.0, matrix_sum = 0.0;
    double integer_min = HUGE_VAL, integer_max = 0.0;
    double integer_stddev = 0.0;
    unsigned measured = repeat - warmup_count;
    for (unsigned i = 0u; i < repeat; ++i) {
        integer_ms[i] = runs[i].integer_ms;
        memory_ms[i] = runs[i].memory_ms;
        matrix_ms[i] = runs[i].matrix_ms;
        if (i >= warmup_count) {
            integer_sum += runs[i].integer_ms;
            memory_sum += runs[i].memory_ms;
            matrix_sum += runs[i].matrix_ms;
            if (runs[i].integer_ms < integer_min) integer_min = runs[i].integer_ms;
            if (runs[i].integer_ms > integer_max) integer_max = runs[i].integer_ms;
        }
    }
    if (measured > 0u) {
        const double mean = integer_sum / measured;
        for (unsigned i = warmup_count; i < repeat; ++i) {
            const double difference = runs[i].integer_ms - mean;
            integer_stddev += difference * difference;
        }
        integer_stddev = measured > 1u
            ? sqrt(integer_stddev / (measured - 1u)) : 0.0;
    }
    fputs("\"suite\":{\"schema\":\"pytyliki.suite.v1\",", out);
    fprintf(out, "\"repeat\":%u,\"warmup_runs\":%u,\"measured_runs\":%u,\"runs\":[",
            repeat, warmup_count, measured);
    for (unsigned i = 0u; i < repeat; ++i) {
        if (i != 0u) fputc(',', out);
        fprintf(out,
            "{\"run\":%u,\"warmup\":%s,\"iterations\":%llu,"
            "\"memory_mib\":%u,\"passes\":%u,\"integer_ms\":%.6f,"
            "\"memory_ms\":%.6f,\"matrix_ms\":%.6f,\"checksum\":%llu,"
            "\"integrity_ok\":%s}",
            i + 1u, i < warmup_count ? "true" : "false",
            (unsigned long long)runs[i].iterations, runs[i].memory_mib,
            runs[i].passes, runs[i].integer_ms, runs[i].memory_ms,
            runs[i].matrix_ms, (unsigned long long)runs[i].checksum,
            runs[i].integrity_ok ? "true" : "false");
    }
    fprintf(out,
        "],\"statistics\":{\"integer_ms\":{\"minimum\":%.6f,\"maximum\":%.6f,"
        "\"mean\":%.6f,\"median\":%.6f,\"sample_stddev\":%.6f,"
        "\"coefficient_of_variation\":%.6f},"
        "\"memory_ms\":{\"mean\":%.6f,\"median\":%.6f},"
        "\"matrix_ms\":{\"mean\":%.6f,\"median\":%.6f}},"
        "\"timing_note\":\"Host-dependent wall-clock measurements; not a guaranteed performance claim.\"}",
        integer_min, integer_max, integer_sum / measured,
        median_of(integer_ms + warmup_count, measured), integer_stddev,
        integer_sum > 0.0 ? integer_stddev / (integer_sum / measured) : 0.0,
        memory_sum / measured, median_of(memory_ms + warmup_count, measured),
        matrix_sum / measured, median_of(matrix_ms + warmup_count, measured));
}

static FILE *open_report_file(const char *path) {
#if defined(_MSC_VER)
    FILE *file = NULL;
    if (fopen_s(&file, path, "wb") != 0) return NULL;
    return file;
#else
    return fopen(path, "wb");
#endif
}

static void usage(void) {
    puts("Pytyliki Processor Systems Workstation 0.7.0\n"
         "Usage:\n"
         "  pytyliki [--profile] [--capabilities] [--benchmark] [--suite] [--e2k-profile]\n"
         "           [--improvement-plan] [--trimatrix [DEPTH]] [--syntax-pie] [--hw-rules] [--pipeline] [--processor-catalog] [--policy-check ROLE ACTION] [--evolve] [--evolution-rounds N] [--review-processor FILE] (alias: --analyze FILE) [--json FILE]\n"
         "  pytyliki --budget [--budget-amount UAH] [--budget-scenario weekly|groceries|transport|coffee|household|learning|reserve]\n"
         "           [--budget-set food|transport|household|digital|leisure|reserve UAH]\n"
         "  pytyliki --divide INTEGER INTEGER | --partition ITEMS WORKERS [MIN_GRAIN]\n"
         "  pytyliki --partition-auto ITEMS [MIN_GRAIN]\n"
         "  pytyliki --thread-recovery FILE.csv | --thread-recovery-demo | --ras-whea\n"
         "  pytyliki --ras-evidence JOURNAL.bin (poll and atomically persist OS RAS evidence)\n"
         "  pytyliki --embedded profiles|profile ID|budget ID TEXT RODATA DATA BSS STACK|template FILE.c\n"
         "  pytyliki --architectures | --architecture-profile NAME | --systems | --systems-lab\n"
         "  pytyliki --budget [--budget-amount UAH] [--budget-scenario NAME]\n"
         "  pytyliki --explain PYT-E0107 | --syntax-pie | --trimatrix [DEPTH]\n"
         "Processor inspection is read-only. Measurements and workload planning are bounded.");
}
static void print_berry_core_catalog(void) {
    const pl_berry_core_command *items = NULL;
    size_t count = pl_berry_core_catalog(&items);
    puts("Berry processor-core command catalogue (dry-run planner):");
    for (size_t i = 0u; i < count; ++i)
        printf("%02u | %-12s | %-18s | %-28s | %s\n",
               (unsigned)i + 1u, items[i].name, items[i].virtue,
               items[i].operation, items[i].description);
    puts("No hardware interrupt, register write, affinity change, or firmware operation is performed.");
}
static int dispatch_berry_core(const char *name, unsigned core) {
    const pl_berry_core_command *items = NULL;
    size_t count = pl_berry_core_catalog(&items);
    pl_berry_core_request request;
    pl_berry_core_result result;
    size_t i;
    for (i = 0u; i < count; ++i)
        if (strcmp(items[i].name, name) == 0) break;
    if (i == count) { fprintf(stderr, "Unknown berry command: %s\n", name); return 2; }
    request.command = items[i].id;
    request.target_logical_core = core;
    if (pl_berry_core_dispatch(&request, &result) != 0) {
        fprintf(stderr, "Core command rejected: %s\n", result.detail[0] ? result.detail : "invalid request");
        return 2;
    }
    printf("%s -> logical core %u | %s | PLANNED ONLY | hardware modified: no\n",
           result.command_name, result.target_logical_core, result.operation);
    return 0;
}
static int budget_category_index(const char *name) { const char *names[] = {"food","transport","household","digital","leisure","reserve"}; for (int i=0;i<6;i++) if(strcmp(name,names[i])==0) return i; return -1; }
static int parse_u64(const char *s, uint64_t *out) {
    char *end = NULL;
    unsigned long long value;
    if (s == NULL || s[0] == '\0' || s[0] == '-' || out == NULL) return -1;
    errno = 0;
    value = strtoull(s, &end, 10);
    if (end == s || *end != '\0' || errno == ERANGE) return -1;
    *out = (uint64_t)value;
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

static int print_partition(uint64_t items, uint64_t available_workers,
                           uint64_t minimum_grain) {
    uint64_t workers = 0u;
    pl_partition_plan plan;
    if (pl_division_recommend_workers(items, available_workers,
                                      minimum_grain, &workers) != 0) {
        fputs("Partition request rejected: invalid worker count or minimum grain.\n", stderr);
        return 2;
    }
    if (workers == 0u) {
        puts("No work items: no partitions required.");
        return 0;
    }
    if (pl_partition_plan_create(items, workers, &plan) != 0) {
        fputs("Partition plan exceeds the configured safety limit.\n", stderr);
        return 2;
    }
    printf("Balanced partition plan: items=%" PRIu64
           " available-workers=%" PRIu64 " minimum-grain=%" PRIu64
           " recommended-workers=%" PRIu64 "\n",
           items, available_workers, minimum_grain, workers);
    for (uint64_t i = 0u; i < workers; ++i) {
        uint64_t offset = 0u, count = 0u;
        if (pl_partition_plan_range(&plan, i, &offset, &count) != 0) return 1;
        printf("  worker-%" PRIu64 ": offset=%" PRIu64 " count=%" PRIu64 "\n",
               i, offset, count);
    }
    puts("Planning only: no threads are spawned and CPU affinity is unchanged.");
    return 0;
}

static void print_trimatrix(unsigned depth) {
    pl_tma_plan plan;
    pl_tma_step step;
    const pl_tma_cell *cells = NULL;
    size_t count = pl_tma_catalog(&cells);
    if (count != PL_TMA_CELL_COUNT || pl_tma_plan_init(&plan, depth) != 0) {
        fputs("TriMatrix depth must be 1..100.\n", stderr);
        return;
    }
    printf("TriMatrix AutoForge: 3 lines x 3 matrices x 3 stages | %u generations | %u steps\n",
           depth, pl_tma_plan_total(&plan));
    while (pl_tma_plan_next(&plan, &step) == 1)
        printf("%04u | generation %03u | %-8s | %-16s | %s\n",
               step.step, step.depth, pl_tma_line_name(step.cell.line),
               pl_tma_matrix_name(step.cell.matrix), step.cell.name);
}

static void print_improvement_plan(void) {
    const pl_improvement_capability *items = NULL;
    size_t count = pl_improvement_catalog(&items);
    puts("Recursive processor improvement capability matrix:");
    for (size_t i = 0u; i < count; ++i)
        printf("%02u | %-18s | %-16s | %-28s | %s\n", items[i].id,
               items[i].function_name, items[i].room_name,
               items[i].level_name, items[i].operation);
    puts("Lifecycle: observe -> diagnose -> propose -> implement -> verify -> evaluate -> review -> integrate -> learn -> improve-engine");
    printf("Evidence-gated iteration target: %llu (maximum %llu)\n",
           (unsigned long long)PL_IMPROVEMENT_DEFAULT_ITERATIONS,
           (unsigned long long)PL_IMPROVEMENT_MAX_ITERATIONS);
    puts("The 66,666,666x ambition is not a guaranteed multiplier; progress requires measured evidence.");
    puts("Integration requires human approval. This command displays the plan; it does not rewrite or merge code.");
}
static void print_system_enhancements(void) {
    const pl_system_enhancement *items = NULL;
    size_t count = pl_system_enhancements(&items);
    puts("Twenty-system engineering contract catalogue:");
    for (size_t i = 0u; i < count; ++i) {
        printf("%02u | %-22s | %-14s | %s\n",
               items[i].id, items[i].name,
               pl_system_domain_name(items[i].domain), items[i].objective);
    }
    puts("These are acceptance contracts and roadmap tracks, not claims of completed features.");
}

static void print_systems_lab(void) {
    const pl_systems_function_info *items = NULL;
    size_t count = pl_systems_lab_catalog(&items);
    puts("33-function blockchain and processor systems lab:");
    for (size_t i = 0u; i < count; ++i)
        printf("%02u | %-36s | %-16s | %s\n", items[i].id,
               items[i].name, pl_systems_mode_name(items[i].mode), items[i].description);
    puts("Blockchain proofs use supplied cryptographic adapters; VM/CPU effects are local simulations or plans.");
    puts("No provider limits are bypassed; no physical clock, voltage, PMU, CAT, firmware or microcode registers are written.");
}

static void print_architecture_atlas(void) {
    const pl_architecture_profile *items = NULL;
    size_t count = pl_architecture_atlas_catalog(&items);
    puts("Architecture systems atlas (14 targets):");
    for (size_t i = 0u; i < count; ++i) {
        const pl_architecture_profile *p = &items[i];
        printf("%02u | %-12s | %-16s | %2u-bit | %-12s | %s\n",
               p->id, p->name, p->class_name, p->word_bits,
               p->endianness, p->execution_model);
        printf("    Toolchain: %s\n    Diagnostics: %s\n",
               p->toolchain_hint, p->diagnostic_focus);
    }
    puts("Reference metadata only; no toolchain is assumed installed and no hardware is modified.");
}
static int print_architecture_profile(const char *name) {
    pl_architecture_profile p;
    int result = pl_architecture_atlas_find(name, &p);
    if (result != 0) {
        fprintf(stderr, "Unknown architecture profile: %s\n", name ? name : "(null)");
        return 2;
    }
    printf("%s | %s | %s | %u-bit | %s-endian\n",
           p.name, p.family, p.class_name, p.word_bits, p.endianness);
    printf("Execution: %s\nToolchains: %s\nDiagnostics: %s\n",
           p.execution_model, p.toolchain_hint, p.diagnostic_focus);
    puts("This is a reference profile, not a live compatibility or toolchain-availability verdict.");
    return 0;
}

static void print_syntax_pie(void) {
    const pl_syntax_pie_layer *items = NULL;
    size_t count = pl_syntax_pie_catalog(&items);
    puts("Syntax-pie function layers (20 levels):");
    for (size_t i = 0u; i < count; ++i)
        printf("%02u | %-16s | %-16s | %-16s | %s\n", items[i].id,
               items[i].function_name, items[i].room_name,
               items[i].level_name, items[i].operation);
    puts("Lifecycle: observe -> diagnose -> propose -> implement -> verify -> evaluate -> review -> integrate -> learn -> improve-engine");
    printf("Evidence-gated iteration target: %llu (maximum %llu)\n",
           (unsigned long long)PL_IMPROVEMENT_DEFAULT_ITERATIONS,
           (unsigned long long)PL_IMPROVEMENT_MAX_ITERATIONS);
    puts("The 66,666,666x ambition is not a guaranteed multiplier; progress requires measured evidence.");
    puts("Integration requires human approval. This command displays the plan; it does not rewrite or merge code.");
}
static void print_hw_report(void) {
    pl_hw_metrics metrics = {0};
    pl_hw_report report;
    size_t i;
    if (pl_hw_evaluate(&metrics, &report) != 0) { fputs("Hardware rule evaluation failed.\n", stderr); return; }
    printf("Hardware rules evaluated: %zu (implemented rules only)\n", report.rules_evaluated);
    puts("No live hardware-counter input was supplied; these are evidence/process gates, not measured CPU defects.");
    for (i = 0; i < report.findings_count; ++i) {
        const pl_hw_finding *f = &report.findings[i];
        printf("  [%03u] %s / %s: %s\n      %s\n", f->id, pl_hw_domain_name(f->domain), pl_hw_severity_name(f->severity), f->title, f->recommendation);
    }
}
static void print_foundations(int pipeline, int catalog, int policy, pl_pipeline_target target, pl_role role, pl_action action) {
    if (pipeline) {
        pl_pipeline_plan plan; size_t i;
        if (pl_pipeline_build(target, &plan) != 0) { fputs("Pipeline plan failed.\n", stderr); return; }
        printf("Reference pipeline for %s:\n", pl_pipeline_target_name(target));
        for (i = 0; i < plan.stage_count; ++i) printf("%u. %s\n", (unsigned)(i + 1u), pl_pipeline_stage_name(plan.stages[i]));
        puts("Semantic equivalence and human review are mandatory; this is a plan, not an active transpiler.");
    }
    if (catalog) {
        size_t i; pl_processor_rule rule;
        puts("Processor engineering workflow catalogue:");
        for (i = 0; i < pl_processor_catalog_count(); ++i) if (pl_processor_catalog_get(i, &rule) == 0)
            printf("- %s | %s | %s | source=%s | expert-signoff=required\n", rule.id, pl_processor_domain_name(rule.domain), rule.title, rule.evidence_source);
    }
    if (policy) {
        int allowed = pl_policy_authorize(role, action);
        printf("Authorization: %s (role=%s, action=%s)\n", allowed ? "ALLOW" : "DENY", pl_policy_role_name(role), pl_policy_action_name(action));
    }
}

static void print_e2k_profile(void) {
    pl_processor_snapshot profile;
    if (pl_processor_scan(&profile) != 0) {
        fputs("Target profile scan failed.\n", stderr);
        return;
    }
    printf("Build architecture: %s\n", profile.architecture);
    puts("Compiler identification: unavailable in the current processor snapshot ABI");
    puts("VLIW scheduling and software pipelining: delegated to the actual target compiler");
    puts("AETHER-ANAS native backend: not implemented (target profile only)");
    puts("No fixed issue width, ALU count, register count, or cycle model is assumed.");
}

static void print_profile(void) {
    pl_processor_snapshot p; if(pl_processor_scan(&p)!=0){fprintf(stderr,"Processor scan failed.\n");return;}
    printf("Architecture: %s\nCPU: %s\nVendor: %s\nLogical processors: %u\nFamily/model: %u/%u\nPhysical memory: %llu MiB | available: %llu MiB\n",
           p.architecture,p.base.model,p.base.vendor,p.base.logical_cpus,p.base.family,p.base.model_id,
           (unsigned long long)p.physical_memory_mib,(unsigned long long)p.available_memory_mib);
    printf("ISA: SSE2=%u SSE4.2=%u AVX-HW=%u OSXSAVE=%u AVX-OS=%u AVX-usable=%u AVX2-usable=%u AVX512F-usable=%u AES=%u FMA-usable=%u virtualization=%u\n",
           p.sse2,p.sse42,p.avx_hw,p.osxsave,p.avx_os_state,p.avx,p.avx2,p.avx512f,p.aes,p.fma,p.virtualization);
    puts("AVX-family usable flags include OS-managed XCR0 vector-state validation; capability reporting does not execute SIMD instructions.");
}
int main(int argc, char **argv) {
    int profile = 0;
    int bench = 0;
    int capabilities = 0;
    int suite = 0;
    int improvement_plan = 0;
    int trimatrix = 0;
    int syntax_pie = 0;
    int hw_rules = 0;
    int pipeline = 0;
    int catalog = 0;
    int policy = 0;
    int evolve = 0;
    int berry_list = 0;
    int e2k_profile = 0;
    int systems = 0;
    int systems_lab = 0;
    int architectures = 0;
    int budget_requested = 0;
    int json_stdout = 0;
    unsigned repeat = 1u;
    unsigned evolution_rounds = 8u;
    unsigned trimatrix_depth = 1u;
    const char *architecture_name = NULL;
    const char *berry_name = NULL;
    unsigned berry_core = 0u;
    const char *analyze = NULL;
    const char *json_path = NULL;
    const char *error_code = NULL;
    const char *budget_scenario = "weekly";
    int64_t budget_limit = 500;
    int budget_set[PL_BUDGET_CATEGORY_COUNT] = {0};
    int64_t budget_values[PL_BUDGET_CATEGORY_COUNT] = {0};
    pl_pipeline_target pipeline_target = PL_TARGET_C11;
    pl_role policy_role = PL_ROLE_VIEWER;
    pl_action policy_action = PL_ACTION_READ;

    if (argc > 1) {
        const int division_status = pl_division_cli(argc, argv);
        if (division_status >= 0) return division_status;
    }
    if (argc == 2 && strcmp(argv[1], "--ras-whea") == 0)
        return pl_ras_provider_cli();
    if (argc == 3 && strcmp(argv[1], "--ras-evidence") == 0)
        return pl_ras_evidence_cli(argv[2]);
    if (argc == 2 && strcmp(argv[1], "--thread-recovery-demo") == 0)
        return pl_thread_recovery_demo_cli();
    if (argc == 3 && strcmp(argv[1], "--thread-recovery") == 0)
        return pl_thread_recovery_cli(argv[2]);
    if (argc > 1 && strcmp(argv[1], "--embedded") == 0)
        return pl_embedded_cli(argc - 1, argv + 1);
    int profile=0,bench=0,capabilities=0,suite=0,improvement_plan=0,trimatrix=0,syntax_pie=0,hw_rules=0,pipeline=0,catalog=0,policy=0,evolve=0,berry_list=0,e2k_profile=0,systems=0,systems_lab=0,architectures=0; const char *architecture_name=NULL; const char *berry_name=NULL; unsigned berry_core=0u; const char *analyze=NULL,*json=NULL;
    int json_stdout=0;
    unsigned repeat=1u;
    pl_pipeline_target pipeline_target=PL_TARGET_C11; pl_role policy_role=PL_ROLE_VIEWER; pl_action policy_action=PL_ACTION_READ;
    unsigned evolution_rounds=8u;
    int budget=0, budget_set[PL_BUDGET_CATEGORY_COUNT]={0};
    int64_t budget_limit=500, budget_values[PL_BUDGET_CATEGORY_COUNT]={0};
    const char *budget_scenario="weekly";
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"--profile")) profile=1;
        else if(!strcmp(argv[i],"--e2k-profile")) e2k_profile=1;
        else if(!strcmp(argv[i],"--capabilities")) capabilities=1;
        else if(!strcmp(argv[i],"--benchmark")) bench=1;
        else if(!strcmp(argv[i],"--suite")) suite=1;
        else if(!strcmp(argv[i],"--repeat")&&i+1<argc) {
            char *end=NULL;
            unsigned long n=strtoul(argv[++i],&end,10);
            if(!end||*end||n<1u||n>100u) {
                fprintf(stderr,"Repeat count must be 1..100.\n"); return 2;
            }
            repeat = (unsigned)value;
        } else if (strcmp(option, "--improvement-plan") == 0) improvement_plan = 1;
        else if (strcmp(option, "--hw-rules") == 0) hw_rules = 1;
        else if (strcmp(option, "--pipeline") == 0) pipeline = 1;
        else if (strcmp(option, "--processor-catalog") == 0) catalog = 1;
        else if (strcmp(option, "--policy-check") == 0 && i + 2 < argc) {
            policy = 1;
            if (pl_policy_parse_role(argv[++i], &policy_role) != 0 ||
                pl_policy_parse_action(argv[++i], &policy_action) != 0) return 2;
        } else if (strcmp(option, "--target") == 0 && i + 1 < argc) {
            const char *value = argv[++i];
            if (strcmp(value, "c11") == 0) pipeline_target = PL_TARGET_C11;
            else if (strcmp(value, "c23") == 0) pipeline_target = PL_TARGET_C23;
            else {
                fputs("Target must be c11 or c23.\n", stderr);
                return 2;
            }
        } else if (strcmp(option, "--evolve") == 0) evolve = 1;
        else if (strcmp(option, "--evolution-rounds") == 0 && i + 1 < argc) {
            char *end = NULL;
            const unsigned long value = strtoul(argv[++i], &end, 10);
            if (end == argv[i] || *end != '\0' || value < 1u ||
                value > PL_EVOLUTION_MAX_ROUNDS) {
                fprintf(stderr, "Evolution rounds must be 1..%u.\n", PL_EVOLUTION_MAX_ROUNDS);
                return 2;
            }
            evolution_rounds = (unsigned)value;
            evolve = 1;
        } else if (strcmp(option, "--review-processor") == 0 ||
                   strcmp(option, "--analyze") == 0) {
            if (i + 1 >= argc) return 2;
            analyze = argv[++i];
        } else if (strcmp(option, "--json") == 0) {
            if (i + 1 < argc && argv[i + 1][0] != '-') json_path = argv[++i];
            else json_stdout = 1;
        } else if (strcmp(option, "--architectures") == 0) architectures = 1;
        else if (strcmp(option, "--architecture-profile") == 0 && i + 1 < argc)
            architecture_name = argv[++i];
        else if (strcmp(option, "--systems") == 0) systems = 1;
        else if (strcmp(option, "--systems-lab") == 0) systems_lab = 1;
        else if (strcmp(option, "--berry-list") == 0) berry_list = 1;
        else if (strcmp(option, "--berry-command") == 0 && i + 1 < argc)
            berry_name = argv[++i];
        else if (strcmp(option, "--berry-core") == 0 && i + 1 < argc) {
            uint64_t value = 0;
            if (parse_u64(argv[++i], &value) != 0 || value > UINT_MAX) return 2;
            berry_core = (unsigned)value;
        } else if (strcmp(option, "--syntax-pie") == 0) syntax_pie = 1;
        else if (strcmp(option, "--trimatrix") == 0) {
            trimatrix = 1;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                uint64_t value = 0;
                if (parse_u64(argv[++i], &value) != 0 ||
                    value < 1u || value > PL_TMA_MAX_DEPTH) return 2;
                trimatrix_depth = (unsigned)value;
            }
        } else if (strcmp(option, "--budget") == 0) budget_requested = 1;
        else if (strcmp(option, "--budget-amount") == 0 && i + 1 < argc) {
            if (parse_i64(argv[++i], &budget_limit) != 0 ||
                budget_limit < 0 || budget_limit > PL_BUDGET_MAX_UAH) return 2;
            budget_requested = 1;
        } else if (strcmp(option, "--budget-scenario") == 0 && i + 1 < argc) {
            budget_scenario = argv[++i];
            budget_requested = 1;
        } else if (strcmp(option, "--budget-set") == 0 && i + 2 < argc) {
            const int category = budget_category_index(argv[++i]);
            if (category < 0 || parse_i64(argv[++i], &budget_values[category]) != 0 ||
                budget_values[category] < 0 || budget_values[category] > PL_BUDGET_MAX_UAH)
                return 2;
            budget_set[category] = 1;
            budget_requested = 1;
        } else if (strcmp(option, "--explain") == 0 && i + 1 < argc)
            error_code = argv[++i];
        else if (strcmp(option, "--help") == 0) {
            usage();
            return 0;
        } else {
            fprintf(stderr, "Unknown or incomplete option: %s\n", option);
            usage();
            return 2;
        }
        else if(!strcmp(argv[i],"--improvement-plan")) improvement_plan=1;
        else if(!strcmp(argv[i],"--hw-rules")) hw_rules=1;
        else if(!strcmp(argv[i],"--pipeline")) pipeline=1;
        else if(!strcmp(argv[i],"--processor-catalog")) catalog=1;
        else if(!strcmp(argv[i],"--evolve")) evolve=1;
        else if(!strcmp(argv[i],"--evolution-rounds")&&i+1<argc){char *end=NULL;unsigned long n=strtoul(argv[++i],&end,10);if(!end||*end||n<1u||n>PL_EVOLUTION_MAX_ROUNDS){fprintf(stderr,"Evolution rounds must be 1..%u.\n",PL_EVOLUTION_MAX_ROUNDS);return 2;}evolution_rounds=(unsigned)n;evolve=1;}
        else if(!strcmp(argv[i],"--target")&&i+1<argc){const char *v=argv[++i];if(!strcmp(v,"c11"))pipeline_target=PL_TARGET_C11;else if(!strcmp(v,"c23"))pipeline_target=PL_TARGET_C23;else return 2;}
        else if(!strcmp(argv[i],"--policy-check")&&i+2<argc){policy=1;if(pl_policy_parse_role(argv[++i],&policy_role)!=0||pl_policy_parse_action(argv[++i],&policy_action)!=0)return 2;}
        else if((!strcmp(argv[i],"--review-processor")||!strcmp(argv[i],"--analyze"))&&i+1<argc) analyze=argv[++i];
        else if(!strcmp(argv[i],"--json")&&i+1<argc) json=argv[++i];
        else if(!strcmp(argv[i],"--help")){usage();return 0;}
        else {fprintf(stderr,"Unknown or incomplete option: %s\n",argv[i]);usage();return 2;}
    }
    if(e2k_profile) print_e2k_profile();
    if(berry_list) { print_berry_core_catalog(); if(argc==2) return 0; }
    if(berry_name) return dispatch_berry_core(berry_name,berry_core);
    if(systems) print_system_enhancements();
    if(systems_lab) print_systems_lab();
    if(architectures) print_architecture_atlas();
    if(architecture_name) return print_architecture_profile(architecture_name);
    if(improvement_plan) print_improvement_plan();
    if(hw_rules) print_hw_report();
    if(pipeline||catalog||policy) print_foundations(pipeline,catalog,policy,pipeline_target,policy_role,policy_action);
    if(policy && !pl_policy_authorize(policy_role,policy_action)) return 3;
    if((improvement_plan || syntax_pie || trimatrix || e2k_profile) && (argc==2 || (trimatrix && argc<=3))) return 0;
    if(!profile&&!bench&&!suite&&!capabilities&&!analyze&&!json&&!improvement_plan&&!trimatrix&&!syntax_pie&&!hw_rules&&!pipeline&&!catalog&&!policy&&!evolve&&!e2k_profile){profile=1;bench=1;}
    pl_cpu_info cpu; pl_benchmark b={0}; pl_analysis a={0}; char details[8192]={0};
    if(pl_cpu_profile(&cpu)!=0)return 1;
    if((profile||capabilities))print_profile();
    if(bench){if(pl_run_benchmark(UINT64_C(10000000),&b)!=0)return 1;printf("Benchmark: %llu iterations, %.3f ms, %.1f iterations/ms\n",(unsigned long long)b.iterations,b.elapsed_ms,b.score);}
    if(suite){pl_suite_result sr;int rc=pl_processor_benchmark_suite(UINT64_C(12000000),8,4,&sr);if(rc!=0){fprintf(stderr,"Processor suite failed (%d).\n",rc);return 1;}printf("Suite: integer %.2f ms | memory %.2f ms | matrix %.2f ms | checksum %llu | integrity %s\n",sr.integer_ms,sr.memory_ms,sr.matrix_ms,(unsigned long long)sr.checksum,sr.integrity_ok?"PASS":"CHECK");}
    if(analyze){if(pl_analyze_file(analyze,&a,details,sizeof(details))!=0){fprintf(stderr,"Could not inspect processor source: %s\n",analyze);return 1;}printf("Processor implementation review: %u file(s), %u finding(s), %u read error(s)\n%s",a.files_scanned,a.findings,a.read_errors,details);}
    if(json){if(pl_write_json(json,&cpu,&b,&a)!=0){fprintf(stderr,"Could not write JSON report: %s\n",json);return 1;}printf("JSON report: %s\n",json);}
    if(evolve){
        pl_processor_snapshot snapshot;
        pl_evolution_input input = {0};
        pl_evolution_report report;
        input.benchmark_samples = bench ? 1u : 0u;
        if (pl_processor_scan(&snapshot) == 0) {
            input.architecture_known = strcmp(snapshot.architecture, "unknown") != 0 ? 1u : 0u;
            input.memory_mib = snapshot.physical_memory_mib > PL_EVOLUTION_MAX_MEMORY_MIB
                ? PL_EVOLUTION_MAX_MEMORY_MIB : (unsigned)snapshot.physical_memory_mib;
        }
        input.tests_passed = 0u;
        if (pl_evolution_run(&input, evolution_rounds, &report) != 0) return 1;
        printf("HyperFusion: %u round(s), %llu module calls, %llu directed interactions\n",
               report.rounds_completed,
               (unsigned long long)report.module_invocations,
               (unsigned long long)report.pairwise_interactions);
        printf("Readiness: %.2f/100 | synergy: %.2f | convergence: %s | promotion gate: %s\n",
               report.readiness_score, report.synergy_score,
               report.converged ? "YES" : "NO",
               report.gate_passed ? "PASS" : "HELD (CI test result required)");
    }

    return 0;
}
