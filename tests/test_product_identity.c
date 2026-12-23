#include "product_identity.h"

#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", \
                __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_canonical_identity(void)
{
    const dak_product_identity_v1 *identity = dak_product_identity_current();
    CHECK(dak_product_identity_validate(identity, sizeof(*identity)));
    CHECK(identity->version == DAK_PRODUCT_IDENTITY_VERSION);
    CHECK(identity->product_id[0] == 'D');
    CHECK(identity->product_id[1] == 'A');
    CHECK(identity->product_id[2] == 'K');
    CHECK(identity->product_id[3] == '\0');
    return 1;
}

static int test_rejects_legacy_or_malformed_identity(void)
{
    dak_product_identity_v1 candidate = {
        (uint32_t)sizeof(dak_product_identity_v1),
        DAK_PRODUCT_IDENTITY_VERSION,
        "DUK"
    };
    CHECK(!dak_product_identity_validate(&candidate, sizeof(candidate)));

    candidate.product_id[0] = 'D';
    candidate.product_id[1] = 'A';
    candidate.product_id[2] = 'K';
    candidate.product_id[3] = '\0';
    candidate.version++;
    CHECK(!dak_product_identity_validate(&candidate, sizeof(candidate)));

    candidate.version = DAK_PRODUCT_IDENTITY_VERSION;
    candidate.struct_size--;
    CHECK(!dak_product_identity_validate(&candidate, sizeof(candidate)));
    CHECK(!dak_product_identity_validate(&candidate, sizeof(candidate) - 1u));
    CHECK(!dak_product_identity_validate(NULL, sizeof(candidate)));
    return 1;
}

int main(void)
{
    CHECK(test_canonical_identity());
    CHECK(test_rejects_legacy_or_malformed_identity());
    puts("Duck product identity contract: PASS");
    return 0;
}
