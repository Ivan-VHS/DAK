#include "dak/production_readiness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define READINESS_LINE_CAP 2048U

static dak_readiness_item catalog[DAK_READINESS_MAX_ITEMS];
static dak_readiness_evidence ledger[DAK_READINESS_MAX_EVIDENCE];

static void print_usage(const char *program)
{
    (void)fprintf(stderr,
        "Usage:\n"
        "  %s validate <catalog.tsv>\n"
        "  %s report <os|app> <catalog.tsv> <evidence.tsv> [--json]\n\n"
        "A candidate is only a recorded evidence state for human review; this tool\n"
        "does not execute the checks or certify hardware, security, or release safety.\n",
        program, program);
}

static int read_line(FILE *file, char *line, size_t capacity, unsigned long *line_number)
{
    size_t length;

    if (fgets(line, (int)capacity, file) == NULL) {
        return feof(file) ? 0 : -1;
    }
    ++(*line_number);
    length = strlen(line);
    if (length > 0U && line[length - 1U] != '\n' && !feof(file)) {
        return -2;
    }
    while (length > 0U && (line[length - 1U] == '\n' || line[length - 1U] == '\r')) {
        line[length - 1U] = '\0';
        --length;
    }
    return 1;
}

static int load_catalog(const char *path, dak_readiness_item *items, size_t *count,
                        char *error, size_t error_capacity)
{
    FILE *file;
    char line[READINESS_LINE_CAP];
    unsigned long line_number = 0UL;
    int read_status;

    *count = 0U;
    file = fopen(path, "rb");
    if (file == NULL) {
        (void)snprintf(error, error_capacity, "cannot-open-catalog:%s", path);
        return -1;
    }

    while ((read_status = read_line(file, line, sizeof(line), &line_number)) > 0) {
        if (line_number == 1UL && strcmp(line, "id\tsection_id\tsection_title\tscope\tdescription") == 0) {
            continue;
        }
        if (line[0] == '\n' || line[0] == '\r' || line[0] == '\0') {
            continue;
        }
        if (*count >= DAK_READINESS_MAX_ITEMS) {
            (void)snprintf(error, error_capacity, "catalog-exceeds-%u-items", DAK_READINESS_MAX_ITEMS);
            (void)fclose(file);
            return -1;
        }
        if (dak_readiness_parse_catalog_row(line, &items[*count], error, error_capacity) != 0) {
            char detail[128];
            (void)snprintf(detail, sizeof(detail), "%s", error);
            (void)snprintf(error, error_capacity, "catalog-line-%lu:%s", line_number, detail);
            (void)fclose(file);
            return -1;
        }
        ++(*count);
    }

    if (read_status < 0) {
        (void)snprintf(error, error_capacity, "catalog-read-error-or-line-too-long:%lu", line_number);
        (void)fclose(file);
        return -1;
    }
    if (ferror(file) != 0) {
        (void)snprintf(error, error_capacity, "catalog-io-error:%s", path);
        (void)fclose(file);
        return -1;
    }
    (void)fclose(file);
    return dak_readiness_validate_catalog(items, *count, DAK_READINESS_EXPECTED_ITEMS,
                                           error, error_capacity);
}

static int load_ledger(const char *path, const dak_readiness_item *items, size_t item_count,
                       dak_readiness_evidence *evidence, size_t *count,
                       char *error, size_t error_capacity)
{
    FILE *file;
    char line[READINESS_LINE_CAP];
    unsigned long line_number = 0UL;
    int read_status;

    *count = 0U;
    file = fopen(path, "rb");
    if (file == NULL) {
        (void)snprintf(error, error_capacity, "cannot-open-evidence:%s", path);
        return -1;
    }

    while ((read_status = read_line(file, line, sizeof(line), &line_number)) > 0) {
        if (line_number == 1UL && strcmp(line, "item_id\tprofile\tstatus\tcommand\tartifact\ttarget\trevision") == 0) {
            continue;
        }
        if (line[0] == '\n' || line[0] == '\r' || line[0] == '\0') {
            continue;
        }
        if (*count >= DAK_READINESS_MAX_EVIDENCE) {
            (void)snprintf(error, error_capacity, "evidence-exceeds-%u-records", DAK_READINESS_MAX_EVIDENCE);
            (void)fclose(file);
            return -1;
        }
        if (dak_readiness_parse_evidence_row(line, &evidence[*count], error, error_capacity) != 0) {
            char detail[128];
            (void)snprintf(detail, sizeof(detail), "%s", error);
            (void)snprintf(error, error_capacity, "evidence-line-%lu:%s", line_number, detail);
            (void)fclose(file);
            return -1;
        }
        ++(*count);
    }

    if (read_status < 0) {
        (void)snprintf(error, error_capacity, "evidence-read-error-or-line-too-long:%lu", line_number);
        (void)fclose(file);
        return -1;
    }
    if (ferror(file) != 0) {
        (void)snprintf(error, error_capacity, "evidence-io-error:%s", path);
        (void)fclose(file);
        return -1;
    }
    (void)fclose(file);
    return dak_readiness_validate_evidence(items, item_count, evidence, *count,
                                            error, error_capacity);
}

static dak_readiness_status find_status(const dak_readiness_evidence *evidence,
                                        size_t evidence_count,
                                        unsigned int item_id,
                                        dak_readiness_profile profile)
{
    size_t index;
    for (index = 0U; index < evidence_count; ++index) {
        if (evidence[index].item_id == item_id && evidence[index].profile == profile) {
            return evidence[index].status;
        }
    }
    return DAK_READINESS_STATUS_UNKNOWN;
}

static void print_json_string(const char *value)
{
    const unsigned char *cursor = (const unsigned char *)value;
    (void)putchar('"');
    while (*cursor != 0U) {
        if (*cursor == '"' || *cursor == '\\') {
            (void)putchar('\\');
            (void)putchar((int)*cursor);
        } else if (*cursor < 0x20U) {
            (void)printf("\\u%04x", (unsigned int)*cursor);
        } else {
            (void)putchar((int)*cursor);
        }
        ++cursor;
    }
    (void)putchar('"');
}

static void print_json_report(const dak_readiness_item *items, size_t item_count,
                              const dak_readiness_evidence *evidence, size_t evidence_count,
                              dak_readiness_profile profile,
                              const dak_readiness_summary *summary)
{
    size_t index;
    bool first = true;

    (void)printf("{\"schema\":\"dak.production-readiness.report.v1\",\"profile\":\"%s\",",
                 dak_readiness_profile_name(profile));
    (void)printf("\"summary\":{\"total\":%zu,\"unknown\":%zu,\"planned\":%zu,\"partial\":%zu,\"verified\":%zu,\"blocked\":%zu,\"candidate_for_review\":%s},",
                 summary->total, summary->unknown, summary->planned, summary->partial,
                 summary->verified, summary->blocked,
                 summary->candidate_for_review ? "true" : "false");
    (void)printf("\"items\":[");
    for (index = 0U; index < item_count; ++index) {
        const dak_readiness_item *item = &items[index];
        const bool applies = item->scope == DAK_READINESS_SCOPE_BOTH ||
            (item->scope == DAK_READINESS_SCOPE_OS && profile == DAK_READINESS_PROFILE_OS) ||
            (item->scope == DAK_READINESS_SCOPE_APP && profile == DAK_READINESS_PROFILE_APP);
        if (!applies) {
            continue;
        }
        if (!first) {
            (void)putchar(',');
        }
        first = false;
        (void)printf("{\"id\":%u,\"section_id\":%u,\"scope\":\"%s\",\"status\":\"%s\",\"description\":",
                     item->id, item->section_id, dak_readiness_scope_name(item->scope),
                     dak_readiness_status_name(find_status(evidence, evidence_count, item->id, profile)));
        print_json_string(item->description);
        (void)putchar('}');
    }
    (void)puts("]}");
}

static void print_text_report(const dak_readiness_summary *summary,
                              dak_readiness_profile profile)
{
    (void)printf("Production readiness — profile: %s\n", dak_readiness_profile_name(profile));
    (void)printf("Total: %zu | verified: %zu | partial: %zu | planned: %zu | blocked: %zu | unknown: %zu\n",
                 summary->total, summary->verified, summary->partial, summary->planned,
                 summary->blocked, summary->unknown);
    if (summary->candidate_for_review) {
        (void)puts("State: candidate for human go/no-go review (not an automatic release approval).");
    } else {
        (void)puts("State: NOT READY — missing, partial, planned or blocked evidence remains.");
    }
}

int main(int argc, char **argv)
{
    char error[256] = {0};
    size_t item_count = 0U;
    size_t evidence_count = 0U;

    if (argc == 3 && strcmp(argv[1], "validate") == 0) {
        if (load_catalog(argv[2], catalog, &item_count, error, sizeof(error)) != 0) {
            (void)fprintf(stderr, "catalog-invalid: %s\n", error);
            return 2;
        }
        (void)printf("catalog-valid: %zu items across 13 sections\n", item_count);
        return 0;
    }

    if ((argc == 5 || argc == 6) && strcmp(argv[1], "report") == 0) {
        dak_readiness_profile profile;
        dak_readiness_summary summary;
        const bool json_output = argc == 6 && strcmp(argv[5], "--json") == 0;

        if (argc == 6 && !json_output) {
            print_usage(argv[0]);
            return 2;
        }
        if (strcmp(argv[2], "os") == 0) {
            profile = DAK_READINESS_PROFILE_OS;
        } else if (strcmp(argv[2], "app") == 0) {
            profile = DAK_READINESS_PROFILE_APP;
        } else {
            (void)fprintf(stderr, "invalid-profile: expected os or app\n");
            return 2;
        }
        if (load_catalog(argv[3], catalog, &item_count, error, sizeof(error)) != 0) {
            (void)fprintf(stderr, "catalog-invalid: %s\n", error);
            return 2;
        }
        if (load_ledger(argv[4], catalog, item_count, ledger, &evidence_count,
                        error, sizeof(error)) != 0) {
            (void)fprintf(stderr, "evidence-invalid: %s\n", error);
            return 2;
        }
        if (dak_readiness_evaluate(catalog, item_count, ledger, evidence_count,
                                   profile, &summary, error, sizeof(error)) != 0) {
            (void)fprintf(stderr, "evaluation-failed: %s\n", error);
            return 2;
        }
        if (json_output) {
            print_json_report(catalog, item_count, ledger, evidence_count, profile, &summary);
        } else {
            print_text_report(&summary, profile);
        }
        return summary.candidate_for_review ? 0 : 3;
    }

    print_usage(argv[0]);
    return 2;
}
