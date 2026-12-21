#include "dak/production_readiness.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(condition, message) \
    do { \
        if (!(condition)) { \
            (void)fprintf(stderr, "FAIL: %s (line %d)\n", message, __LINE__); \
            ++failures; \
        } \
    } while (0)

static dak_readiness_item make_item(unsigned int id, dak_readiness_scope scope)
{
    dak_readiness_item item;
    (void)memset(&item, 0, sizeof(item));
    item.id = id;
    item.section_id = 1U;
    item.scope = scope;
    (void)snprintf(item.section_title, sizeof(item.section_title), "Boot and lifecycle");
    (void)snprintf(item.description, sizeof(item.description), "Bounded startup behavior is verified.");
    return item;
}

static dak_readiness_evidence make_evidence(unsigned int id,
                                            dak_readiness_profile profile,
                                            dak_readiness_status status)
{
    dak_readiness_evidence record;
    (void)memset(&record, 0, sizeof(record));
    record.item_id = id;
    record.profile = profile;
    record.status = status;
    if (status == DAK_READINESS_STATUS_VERIFIED) {
        (void)snprintf(record.command, sizeof(record.command), "ctest --output-on-failure");
        (void)snprintf(record.artifact, sizeof(record.artifact), "artifacts/test-report.txt");
        (void)snprintf(record.target, sizeof(record.target), "duckos-x86_64-qemu");
        (void)snprintf(record.revision, sizeof(record.revision), "0123456789abcdef");
    }
    return record;
}

static void test_catalog_parser(void)
{
    dak_readiness_item item;
    char error[128] = {0};

    CHECK(dak_readiness_parse_catalog_row(
        "1\t1\tЯдро и загрузка\tOS\tДетерминированный cold boot.\n",
        &item, error, sizeof(error)) == 0, "valid UTF-8 catalog row parses");
    CHECK(item.id == 1U && item.section_id == 1U, "catalog identifiers survive parsing");
    CHECK(item.scope == DAK_READINESS_SCOPE_OS, "OS scope parses");
    CHECK(strcmp(item.description, "Детерминированный cold boot.") == 0,
          "catalog description is preserved");

    CHECK(dak_readiness_parse_catalog_row("0\t1\tSection\tOS\tText", &item,
                                           error, sizeof(error)) != 0,
          "zero item id is rejected");
    CHECK(dak_readiness_parse_catalog_row("4294967296\t1\tSection\tOS\tText", &item,
                                           error, sizeof(error)) != 0,
          "32-bit identifier overflow is rejected on every C ABI");
    CHECK(dak_readiness_parse_catalog_row(" 1\t1\tSection\tOS\tText", &item,
                                           error, sizeof(error)) != 0,
          "leading whitespace in numeric fields is rejected");
    CHECK(dak_readiness_parse_catalog_row("1\t1\tSection\tOTHER\tText", &item,
                                           error, sizeof(error)) != 0,
          "unknown scope is rejected");
    CHECK(dak_readiness_parse_catalog_row("1\t1\tSection\tOS", &item,
                                           error, sizeof(error)) != 0,
          "missing TSV column is rejected");
}

static void test_evidence_parser(void)
{
    dak_readiness_evidence evidence;
    char error[128] = {0};

    CHECK(dak_readiness_parse_evidence_row(
        "1\tos\tverified\tctest --output-on-failure\tartifacts/report.txt\tduckos-x86_64-qemu\t0123456789abcdef\n",
        &evidence, error, sizeof(error)) == 0, "complete verified evidence parses");
    CHECK(evidence.status == DAK_READINESS_STATUS_VERIFIED, "verified status is recognized");
    CHECK(strcmp(evidence.target, "duckos-x86_64-qemu") == 0, "target is preserved");

    CHECK(dak_readiness_parse_evidence_row("1\tos\tverified\tctest\t\tqemu\tsha",
                                           &evidence, error, sizeof(error)) != 0,
          "verified evidence without an artifact is rejected");
    CHECK(dak_readiness_parse_evidence_row("1\tunknown\tpartial\t\t\t\t",
                                           &evidence, error, sizeof(error)) != 0,
          "unknown profile is rejected");
}

static void test_catalog_and_evaluation(void)
{
    dak_readiness_item items[2];
    dak_readiness_evidence evidence[3];
    dak_readiness_summary summary;
    char error[128] = {0};

    items[0] = make_item(1U, DAK_READINESS_SCOPE_OS);
    items[1] = make_item(2U, DAK_READINESS_SCOPE_BOTH);
    CHECK(dak_readiness_validate_catalog(items, 2U, 2U, error, sizeof(error)) == 0,
          "two ordered catalog entries validate");

    items[1].id = 1U;
    CHECK(dak_readiness_validate_catalog(items, 2U, 2U, error, sizeof(error)) != 0,
          "duplicate and non-sequential catalog id is rejected");
    items[1] = make_item(2U, DAK_READINESS_SCOPE_BOTH);

    evidence[0] = make_evidence(1U, DAK_READINESS_PROFILE_OS, DAK_READINESS_STATUS_VERIFIED);
    evidence[1] = make_evidence(2U, DAK_READINESS_PROFILE_OS, DAK_READINESS_STATUS_PARTIAL);
    evidence[2] = make_evidence(2U, DAK_READINESS_PROFILE_APP, DAK_READINESS_STATUS_VERIFIED);

    CHECK(dak_readiness_validate_evidence(items, 2U, evidence, 3U,
                                          error, sizeof(error)) == 0,
          "scope-correct OS and app evidence validates");
    CHECK(dak_readiness_evaluate(items, 2U, evidence, 3U, DAK_READINESS_PROFILE_OS,
                                 &summary, error, sizeof(error)) == 0,
          "OS summary evaluates");
    CHECK(summary.total == 2U && summary.verified == 1U && summary.partial == 1U,
          "OS summary counts only matching profile evidence");
    CHECK(!summary.candidate_for_review, "partial evidence blocks candidacy");

    CHECK(dak_readiness_evaluate(items, 2U, evidence, 3U, DAK_READINESS_PROFILE_APP,
                                 &summary, error, sizeof(error)) == 0,
          "app summary evaluates");
    CHECK(summary.total == 1U && summary.verified == 1U && summary.candidate_for_review,
          "app profile evaluates BOTH item independently");

    evidence[2].item_id = 1U;
    CHECK(dak_readiness_validate_evidence(items, 2U, evidence, 3U,
                                          error, sizeof(error)) != 0,
          "evidence for a profile outside item scope is rejected");
    evidence[2] = make_evidence(2U, DAK_READINESS_PROFILE_APP, DAK_READINESS_STATUS_VERIFIED);
    evidence[1] = evidence[0];
    CHECK(dak_readiness_validate_evidence(items, 2U, evidence, 3U,
                                          error, sizeof(error)) != 0,
          "duplicate item and profile evidence is rejected");
}

int main(void)
{
    test_catalog_parser();
    test_evidence_parser();
    test_catalog_and_evaluation();
    if (failures != 0) {
        (void)fprintf(stderr, "%d production-readiness test(s) failed.\n", failures);
        return 1;
    }
    (void)puts("production-readiness: all contract tests passed");
    return 0;
}
