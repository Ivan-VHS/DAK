#include "system_array.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_canonical_spelling(void) {
    static const char *const valid[] = {
        "system_array",
        " system_array ",
        "\tsystem_array\n",
        "system_array;",
        " system_array ; \n"
    };
    size_t index;
    for (index = 0u; index < sizeof(valid) / sizeof(valid[0]); ++index) {
        pl_system_array_directive directive;
        pl_system_array_error error;
        assert(pl_system_array_parse(valid[index], &directive, &error));
        assert(strcmp(pl_system_array_canonical_name(), "system_array") == 0);
        assert(strcmp(directive.spelling, "system_array") == 0);
        assert(directive.alias == PL_SYSTEM_ARRAY_ALIAS_SNAKE);
        assert(directive.prefix_marker == 0u && directive.suffix_marker == 0u);
        assert(!directive.shorthand);
        assert(directive.source_length == strlen("system_array"));
    }
}

static void test_rejects_legacy_and_decorative_forms(void) {
    static const char *const invalid[] = {
        "system(array)", "System(Array)", "SYSTEM_ARRAY", "systemArray",
        "system-array", "system.array", "system::array", "system/array",
        "system\\array", "system[array]", "system",
        "{]+/* system_array >^", "system_array ^>", "system_array { capacity: 64; }",
        "system_array extra"
    };
    size_t index;
    for (index = 0u; index < sizeof(invalid) / sizeof(invalid[0]); ++index) {
        pl_system_array_directive directive;
        pl_system_array_error error;
        assert(!pl_system_array_parse(invalid[index], &directive, &error));
        assert(error.message[0] != '\0');
    }
}

static void test_limits_ascii_and_null_arguments(void) {
    pl_system_array_directive directive;
    pl_system_array_error error;
    char oversized[PL_SYSTEM_ARRAY_MAX_INPUT + 2u];
    memset(oversized, 'x', sizeof(oversized));
    oversized[sizeof(oversized) - 1u] = '\0';
    assert(!pl_system_array_parse(oversized, &directive, &error));
    assert(strstr(error.message, "input limit") != NULL);
    assert(!pl_system_array_parse("system_\xCE\xBBrray", &directive, &error));
    assert(strstr(error.message, "ASCII") != NULL);
    assert(!pl_system_array_parse(NULL, &directive, &error));
    assert(!pl_system_array_parse("system_array", NULL, &error));
}

static void test_json_contract(void) {
    pl_system_array_directive directive;
    pl_system_array_error error;
    FILE *stream = tmpfile();
    char buffer[512];
    size_t count;
    assert(stream != NULL);
    assert(pl_system_array_parse("system_array", &directive, &error));
    assert(pl_system_array_write_json(&directive, stream));
    rewind(stream);
    count = fread(buffer, 1u, sizeof(buffer) - 1u, stream);
    buffer[count] = '\0';
    assert(strstr(buffer, "pytyliki.system-array-ast.v2") != NULL);
    assert(strstr(buffer, "\"kind\":\"system.array\"") != NULL);
    assert(strstr(buffer, "\"prefix_marker\":\"\"") != NULL);
    assert(strstr(buffer, "\"source_execution_performed\":false") != NULL);
    fclose(stream);
}

int main(void) {
    test_canonical_spelling();
    test_rejects_legacy_and_decorative_forms();
    test_limits_ascii_and_null_arguments();
    test_json_contract();
    puts("Pytyliki system-array syntax v2 tests passed");
    return 0;
}
