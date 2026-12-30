#include "json_output.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_json_escapes(void)
{
    static const char input[] =
        "quote \" slash \\ backspace\b formfeed\f newline\n "
        "carriage\r tab\t control\001 UTF-8: \xD0\x96";
    static const char expected[] =
        "\"quote \\\" slash \\\\ backspace\\b formfeed\\f newline\\n "
        "carriage\\r tab\\t control\\u0001 UTF-8: \xD0\x96\"";
    char actual[256];
    FILE *stream = tmpfile();
    size_t length;

    assert(stream != NULL);
    assert(pl_json_write_string(stream, input));
    assert(fflush(stream) == 0);
    assert(fseek(stream, 0L, SEEK_SET) == 0);

    length = fread(actual, 1u, sizeof(actual) - 1u, stream);
    assert(!ferror(stream));
    actual[length] = '\0';
    assert(strcmp(actual, expected) == 0);
    assert(fclose(stream) == 0);
}

static void test_null_input_is_empty_string(void)
{
    char actual[3] = {0};
    FILE *stream = tmpfile();
    size_t length;

    assert(stream != NULL);
    assert(pl_json_write_string(stream, NULL));
    assert(fflush(stream) == 0);
    assert(fseek(stream, 0L, SEEK_SET) == 0);

    length = fread(actual, 1u, sizeof(actual), stream);
    assert(length == 2u);
    assert(strcmp(actual, "\"\"") == 0);
    assert(fclose(stream) == 0);
}

int main(void)
{
    test_json_escapes();
    test_null_input_is_empty_string();
    assert(!pl_json_write_string(NULL, "invalid"));
    puts("native JSON string output tests: PASS");
    return 0;
}
