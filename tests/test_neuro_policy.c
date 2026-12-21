#include "dak/neuro/policy.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static dak_neuro_policy_result check(
    const char *path,
    uint64_t size,
    uint32_t count,
    uint32_t flags)
{
    dak_neuro_policy_result result;
    memset(&result, 0, sizeof(result));
    assert(dak_neuro_policy_check(path, size, count, flags, &result) == 0);
    return result;
}

int main(void)
{
    dak_neuro_policy_result result;

    result = check("agent/neuro_improve.py", 4096u, 1u, 0u);
    assert(result.decision == DAK_NEURO_ANALYZE);

    result = check("src/module.c", 0u, 1u, 0u);
    assert(result.decision == DAK_NEURO_ANALYZE);

    result = check("kernel/core/invariants.c", 1024u, 1u, 0u);
    assert(result.decision == DAK_NEURO_REVIEW_ONLY);

    result = check("../outside.c", 1024u, 1u, 0u);
    assert(result.decision == DAK_NEURO_REJECT);

    result = check("C:/outside.c", 1024u, 1u, 0u);
    assert(result.decision == DAK_NEURO_REJECT);

    result = check("src//module.c", 1024u, 1u, 0u);
    assert(result.decision == DAK_NEURO_REJECT);

    result = check("src/module.md", 1024u, 1u, 0u);
    assert(result.decision == DAK_NEURO_REJECT);

    result = check("vendor/library.c", 1024u, 1u, 0u);
    assert(result.decision == DAK_NEURO_REJECT);

    result = check("src/module.c", (uint64_t)DAK_NEURO_MAX_FILE_BYTES + 1u, 1u, 0u);
    assert(result.decision == DAK_NEURO_REJECT);

    result = check("src/module.c", 1024u, DAK_NEURO_MAX_FILE_COUNT + 1u, 0u);
    assert(result.decision == DAK_NEURO_REJECT);

    result = check("src/module.c", 1024u, 1u, DAK_NEURO_INPUT_BINARY);
    assert(result.decision == DAK_NEURO_REJECT);

    result = check("src/module.c", 1024u, 1u, DAK_NEURO_INPUT_SYMLINK);
    assert(result.decision == DAK_NEURO_REJECT);

    result = check("src/module.c", 1024u, 1u, DAK_NEURO_INPUT_SECRET);
    assert(result.decision == DAK_NEURO_REJECT);

    assert(strcmp(dak_neuro_policy_version(), "1.0.0") == 0);
    assert(dak_neuro_policy_check(NULL, 0u, 1u, 0u, &result) == -1);
    assert(dak_neuro_policy_check("src/a.c", 0u, 1u, 0u, NULL) == -1);

    puts("DAK neuro policy contracts passed");
    return 0;
}
