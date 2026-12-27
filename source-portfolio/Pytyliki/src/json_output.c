#include "json_output.h"

#include <stddef.h>

int pl_json_write_string(FILE *output, const char *value)
{
    const unsigned char *cursor = (const unsigned char *)(value != NULL ? value : "");

    if (output == NULL || fputc('"', output) == EOF) {
        return 0;
    }

    while (*cursor != '\0') {
        const unsigned char byte = *cursor++;
        const char *escape = NULL;

        switch (byte) {
        case '"':  escape = "\\\""; break;
        case '\\': escape = "\\\\"; break;
        case '\b': escape = "\\b"; break;
        case '\f': escape = "\\f"; break;
        case '\n': escape = "\\n"; break;
        case '\r': escape = "\\r"; break;
        case '\t': escape = "\\t"; break;
        default:
            if (byte < 0x20u) {
                if (fprintf(output, "\\u%04x", (unsigned)byte) < 0) {
                    return 0;
                }
            } else if (fputc((int)byte, output) == EOF) {
                return 0;
            }
            break;
        }

        if (escape != NULL && fputs(escape, output) == EOF) {
            return 0;
        }
    }

    return fputc('"', output) != EOF;
}
