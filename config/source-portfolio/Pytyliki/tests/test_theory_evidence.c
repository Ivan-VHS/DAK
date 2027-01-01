#include "theory_evidence.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void begin_snapshot(pl_te_snapshot *snapshot) {
    const char *prefixes[] = {"docs/", "claims/", "tests/vectors/"};
    assert(pl_te_snapshot_begin(snapshot, "Ivan-VHS/Kaskad",
        "0123456789abcdef0123456789abcdef01234567",
        prefixes, sizeof prefixes / sizeof prefixes[0]) == PL_TE_OK);
}

static void test_deterministic_frozen_manifest(void) {
    pl_te_snapshot first;
    pl_te_snapshot second;
    const char source_a[] = "claim: k3-radix-1000\n";
    const char source_b[] = "{\"radix\":1000,\"version\":1}\n";
    char json[4096];
    char too_small[1] = {'x'};
    size_t required;

    begin_snapshot(&first);
    begin_snapshot(&second);

    assert(pl_te_snapshot_add_source(&first, "docs/claims.md",
        source_a, sizeof source_a - 1u) == PL_TE_OK);
    assert(pl_te_snapshot_add_source(&first, "tests/vectors/k3.json",
        source_b, sizeof source_b - 1u) == PL_TE_OK);

    assert(pl_te_snapshot_add_source(&second, "tests/vectors/k3.json",
        source_b, sizeof source_b - 1u) == PL_TE_OK);
    assert(pl_te_snapshot_add_source(&second, "docs/claims.md",
        source_a, sizeof source_a - 1u) == PL_TE_OK);

    assert(pl_te_snapshot_seal(&first) == PL_TE_OK);
    assert(pl_te_snapshot_seal(&second) == PL_TE_OK);
    assert(strcmp(first.snapshot_sha256, second.snapshot_sha256) == 0);
    assert(pl_te_snapshot_verify(&first) == PL_TE_OK);
    assert(pl_te_snapshot_verify(&second) == PL_TE_OK);
    assert(strcmp(first.sources[0].path, "docs/claims.md") == 0);
    assert(first.total_bytes == (sizeof source_a - 1u) + (sizeof source_b - 1u));

    required = pl_te_snapshot_json(&first, NULL, 0u);
    assert(required > 1u);
    assert(pl_te_snapshot_json(&first, too_small, sizeof too_small) == required);
    assert(too_small[0] == 'x');
    assert(pl_te_snapshot_json(&first, json, sizeof json) == required);
    assert(strstr(json, "\"capability\":\"read_only\"") != NULL);
    assert(strstr(json, "\"path\":\"docs/claims.md\"") <
           strstr(json, "\"path\":\"tests/vectors/k3.json\""));
    assert(pl_te_snapshot_add_source(&first, "docs/late.md",
        source_a, sizeof source_a - 1u) == PL_TE_SEALED);
    assert(pl_te_snapshot_seal(&first) == PL_TE_SEALED);
}

static void test_allowlist_and_duplicate_guards(void) {
    pl_te_snapshot snapshot;
    const char bytes[] = "x";

    begin_snapshot(&snapshot);
    assert(pl_te_snapshot_add_source(&snapshot, "../outside.md",
        bytes, sizeof bytes - 1u) == PL_TE_INVALID);
    assert(pl_te_snapshot_add_source(&snapshot, "src/private.c",
        bytes, sizeof bytes - 1u) == PL_TE_INVALID);
    assert(pl_te_snapshot_add_source(&snapshot, "docs/ok.md",
        bytes, sizeof bytes - 1u) == PL_TE_OK);
    assert(pl_te_snapshot_add_source(&snapshot, "docs/ok.md",
        bytes, sizeof bytes - 1u) == PL_TE_INVALID);

    assert(pl_te_snapshot_seal(&snapshot) == PL_TE_OK);
    assert(pl_te_snapshot_verify(&snapshot) == PL_TE_OK);
}

static void test_mutated_source_is_detected(void) {
    pl_te_snapshot snapshot;
    char bytes[] = "immutable";

    begin_snapshot(&snapshot);
    assert(pl_te_snapshot_add_source(&snapshot, "docs/source.md",
        bytes, sizeof bytes - 1u) == PL_TE_OK);
    assert(pl_te_snapshot_seal(&snapshot) == PL_TE_OK);
    bytes[0] = 'I';
    assert(pl_te_snapshot_verify(&snapshot) == PL_TE_INTEGRITY);
    assert(pl_te_snapshot_json(&snapshot, NULL, 0u) == 0u);
}

static void test_revision_prefix_and_budget_validation(void) {
    pl_te_snapshot snapshot;
    const char *prefixes[] = {"docs/"};
    const char *bad_prefixes[] = {"../"};
    const char bytes[] = "x";

    assert(pl_te_snapshot_begin(&snapshot, "Ivan-VHS/Kaskad", "bad",
        prefixes, 1u) == PL_TE_INVALID);
    assert(pl_te_snapshot_begin(&snapshot, "Ivan-VHS/Kaskad",
        "0123456789abcdef0123456789abcdef01234567",
        bad_prefixes, 1u) == PL_TE_INVALID);
    assert(pl_te_snapshot_begin(&snapshot, "Ivan-VHS/Kaskad",
        "0123456789abcdef0123456789abcdef01234567",
        prefixes, 1u) == PL_TE_OK);
    assert(pl_te_snapshot_add_source(&snapshot, "docs/too-large.md",
        bytes, (size_t)PL_TE_MAX_SOURCE_BYTES + 1u) == PL_TE_LIMIT);
    assert(pl_te_snapshot_add_source(&snapshot, "docs/empty.md",
        NULL, 0u) == PL_TE_OK);
    assert(pl_te_snapshot_seal(&snapshot) == PL_TE_OK);
    assert(pl_te_snapshot_verify(&snapshot) == PL_TE_OK);
}

int main(void) {
    test_deterministic_frozen_manifest();
    test_allowlist_and_duplicate_guards();
    test_mutated_source_is_detected();
    test_revision_prefix_and_budget_validation();
    puts("Pytyliki read-only theory snapshot tests passed.");
    return 0;
}
