#include "repository_path_policy.h"

#include <stddef.h>
#include <string.h>

#define DAK_REPOSITORY_PATH_MAX_BYTES 4096u

static int is_forbidden_character(unsigned char value)
{
    if (value < 0x20u || value == 0x7fu) {
        return 1;
    }

    switch (value) {
    case '\\':
    case ':':
    case '"':
    case '<':
    case '>':
    case '|':
    case '?':
    case '*':
        return 1;
    default:
        return 0;
    }
}

dak_repository_path_status dak_repository_path_validate(const char *path)
{
    size_t length;
    size_t segment_start;
    size_t index;

    if (path == NULL || path[0] == '\0') {
        return DAK_REPOSITORY_PATH_EMPTY;
    }

    length = strlen(path);
    if (length > DAK_REPOSITORY_PATH_MAX_BYTES) {
        return DAK_REPOSITORY_PATH_TOO_LONG;
    }

    if (path[0] == '/' || path[0] == '\\' ||
        (length >= 2u &&
         ((path[0] >= 'A' && path[0] <= 'Z') ||
          (path[0] >= 'a' && path[0] <= 'z')) &&
         path[1] == ':')) {
        return DAK_REPOSITORY_PATH_ABSOLUTE;
    }

    segment_start = 0u;
    for (index = 0u; index <= length; ++index) {
        const unsigned char current = (unsigned char)path[index];

        if (index < length && is_forbidden_character(current)) {
            return DAK_REPOSITORY_PATH_INVALID_CHARACTER;
        }

        if (index != length && current != '/') {
            continue;
        }

        if (index == segment_start) {
            return DAK_REPOSITORY_PATH_INVALID_SEGMENT;
        }

        if (index - segment_start == 1u && path[segment_start] == '.') {
            return DAK_REPOSITORY_PATH_INVALID_SEGMENT;
        }

        if (index - segment_start == 2u &&
            path[segment_start] == '.' &&
            path[segment_start + 1u] == '.') {
            return DAK_REPOSITORY_PATH_TRAVERSAL;
        }

        segment_start = index + 1u;
    }

    return DAK_REPOSITORY_PATH_VALID;
}

const char *dak_repository_path_status_name(dak_repository_path_status status)
{
    switch (status) {
    case DAK_REPOSITORY_PATH_VALID:
        return "valid";
    case DAK_REPOSITORY_PATH_EMPTY:
        return "empty";
    case DAK_REPOSITORY_PATH_TOO_LONG:
        return "too-long";
    case DAK_REPOSITORY_PATH_ABSOLUTE:
        return "absolute";
    case DAK_REPOSITORY_PATH_TRAVERSAL:
        return "traversal";
    case DAK_REPOSITORY_PATH_INVALID_SEGMENT:
        return "invalid-segment";
    case DAK_REPOSITORY_PATH_INVALID_CHARACTER:
        return "invalid-character";
    default:
        return "unknown";
    }
}
