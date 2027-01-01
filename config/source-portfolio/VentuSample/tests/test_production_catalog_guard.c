#include "production_catalog_guard.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int expect(int condition, const char *label) {
    if (condition) return 1;
    fprintf(stderr, "FAILED: %s\n", label);
    return 0;
}

int main(void) {
    static const char valid_id[] = "МАСТЕРИНГ-01";
    static const char invalid_utf8[] = {'A', '-', '0', '1', (char)0xC0};
    static const char invalid_syntax[] = "MASTERING/01";
    char long_id[65];

    for (size_t index = 0u; index < sizeof(long_id); ++index) long_id[index] = 'A';

    if (!expect(ventu_production_id_validate(valid_id, sizeof(valid_id) - 1u) == VENTU_PRODUCTION_ID_OK,
                "UTF-8 concept ID is accepted")) return EXIT_FAILURE;
    if (!expect(ventu_production_id_validate(NULL, 0u) == VENTU_PRODUCTION_ID_EMPTY,
                "null identifier is rejected")) return EXIT_FAILURE;
    if (!expect(ventu_production_id_validate("", 0u) == VENTU_PRODUCTION_ID_EMPTY,
                "empty identifier is rejected")) return EXIT_FAILURE;
    if (!expect(ventu_production_id_validate(invalid_utf8, sizeof(invalid_utf8)) == VENTU_PRODUCTION_ID_INVALID_UTF8,
                "malformed UTF-8 is rejected")) return EXIT_FAILURE;
    if (!expect(ventu_production_id_validate(invalid_syntax, sizeof(invalid_syntax) - 1u) == VENTU_PRODUCTION_ID_INVALID_SYNTAX,
                "path-like identifier syntax is rejected")) return EXIT_FAILURE;
    if (!expect(ventu_production_id_validate(long_id, sizeof(long_id)) == VENTU_PRODUCTION_ID_TOO_LONG,
                "oversized identifier is rejected")) return EXIT_FAILURE;
    if (!expect(ventu_production_id_hash(valid_id, sizeof(valid_id) - 1u) != 0u,
                "valid identifier receives a nonzero hash")) return EXIT_FAILURE;
    if (!expect(ventu_production_id_hash(valid_id, sizeof(valid_id) - 1u) ==
                ventu_production_id_hash(valid_id, sizeof(valid_id) - 1u),
                "identifier hash is deterministic")) return EXIT_FAILURE;
    if (!expect(ventu_production_id_hash(invalid_syntax, sizeof(invalid_syntax) - 1u) == 0u,
                "invalid identifier does not receive a hash")) return EXIT_FAILURE;

    puts("Ventu production catalog guard tests passed.");
    return EXIT_SUCCESS;
}
