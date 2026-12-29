#include "system_array.h"

#include <stdio.h>
#include <string.h>

static int is_space_ascii(char value) {
    return value == ' ' || value == '\t' || value == '\r' || value == '\n';
}

static size_t skip_space(const char *source, size_t offset) {
    while (source[offset] != '\0' && is_space_ascii(source[offset])) ++offset;
    return offset;
}

static int set_error(pl_system_array_error *error, size_t offset, const char *message) {
    if (error != NULL) {
        (void)snprintf(error->message, sizeof(error->message), "%s", message);
        error->offset = offset;
    }
    return 0;
}

int pl_system_array_parse(const char *source,
                          pl_system_array_directive *out,
                          pl_system_array_error *error) {
    size_t length = 0u;
    size_t offset = 0u;
    size_t spelling_length = strlen(PL_SYSTEM_ARRAY_CANONICAL);
    size_t index;

    if (error != NULL) memset(error, 0, sizeof(*error));
    if (source == NULL || out == NULL)
        return set_error(error, 0u, "source and output are required");

    while (length <= PL_SYSTEM_ARRAY_MAX_INPUT && source[length] != '\0') {
        if ((unsigned char)source[length] >= 0x80u)
            return set_error(error, length, "source syntax must use ASCII characters");
        ++length;
    }
    if (length == 0u)
        return set_error(error, 0u, "empty system-array directive");
    if (length > PL_SYSTEM_ARRAY_MAX_INPUT)
        return set_error(error, PL_SYSTEM_ARRAY_MAX_INPUT,
                         "system-array directive exceeds the input limit");

    memset(out, 0, sizeof(*out));
    offset = skip_space(source, offset);
    if (strncmp(source + offset, PL_SYSTEM_ARRAY_CANONICAL, spelling_length) != 0)
        return set_error(error, offset, "expected canonical system_array directive");

    if (source[offset + spelling_length] != '\0' &&
        !is_space_ascii(source[offset + spelling_length]) &&
        source[offset + spelling_length] != ';')
        return set_error(error, offset + spelling_length,
                         "unexpected character after system_array");

    out->alias = PL_SYSTEM_ARRAY_ALIAS_SNAKE;
    out->source_offset = offset;
    out->source_length = spelling_length;
    out->shorthand = 0;
    memcpy(out->spelling, PL_SYSTEM_ARRAY_CANONICAL, spelling_length + 1u);

    offset = skip_space(source, offset + spelling_length);
    if (source[offset] == ';') offset = skip_space(source, offset + 1u);
    if (source[offset] != '\0')
        return set_error(error, offset, "unexpected trailing input after system_array");

    for (index = 0u; index < length; ++index) {
        if ((unsigned char)source[index] >= 0x80u)
            return set_error(error, index, "source syntax must use ASCII characters");
    }
    return 1;
}

const char *pl_system_array_alias_name(pl_system_array_alias alias) {
    return alias == PL_SYSTEM_ARRAY_ALIAS_SNAKE ? "snake" : "legacy";
}

const char *pl_system_array_prefix_marker(unsigned marker_id) {
    return marker_id == 0u ? "" : "invalid";
}

const char *pl_system_array_suffix_marker(unsigned marker_id) {
    return marker_id == 0u ? "" : "invalid";
}

const char *pl_system_array_canonical_name(void) {
    return PL_SYSTEM_ARRAY_CANONICAL;
}

int pl_system_array_write_json(const pl_system_array_directive *directive,
                               FILE *output) {
    if (directive == NULL || output == NULL) return 0;
    if (fprintf(output,
                "{\"schema\":\"%s\",\"kind\":\"system.array\","
                "\"canonical\":\"%s\",\"spelling\":\"%s\","
                "\"alias\":\"%s\",\"prefix_marker\":\"\","
                "\"suffix_marker\":\"\",\"shorthand\":false,"
                "\"source_execution_performed\":false}\n",
                PL_SYSTEM_ARRAY_SCHEMA, PL_SYSTEM_ARRAY_CANONICAL,
                directive->spelling,
                pl_system_array_alias_name(directive->alias)) < 0)
        return 0;
    return 1;
}
