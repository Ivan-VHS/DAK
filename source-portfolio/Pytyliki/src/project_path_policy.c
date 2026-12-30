#include "project_path_policy.h"

#include <stddef.h>
#include <string.h>

#define PL_PROJECT_PATH_MAX_BYTES 4096u

static int is_forbidden_path_character(unsigned char value)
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

pl_project_path_status pl_project_path_validate(const char *path)
{
    size_t length;
    size_t segment_start;
    size_t index;

    if (path == NULL || path[0] == '\0') {
        return PL_PROJECT_PATH_EMPTY;
    }

    length = strlen(path);
    if (length > PL_PROJECT_PATH_MAX_BYTES) {
        return PL_PROJECT_PATH_TOO_LONG;
    }

    if (path[0] == '/' || path[0] == '\\' ||
        (length >= 2u &&
         ((path[0] >= 'A' && path[0] <= 'Z') ||
          (path[0] >= 'a' && path[0] <= 'z')) &&
         path[1] == ':')) {
        return PL_PROJECT_PATH_ABSOLUTE;
    }

    segment_start = 0u;
    for (index = 0u; index <= length; ++index) {
        const unsigned char current = (unsigned char)path[index];

        if (index < length && is_forbidden_path_character(current)) {
            return PL_PROJECT_PATH_INVALID_CHARACTER;
        }

        if (index != length && current != '/') {
            continue;
        }

        if (index == segment_start) {
            return PL_PROJECT_PATH_INVALID_SEGMENT;
        }

        if (index - segment_start == 1u && path[segment_start] == '.') {
            return PL_PROJECT_PATH_INVALID_SEGMENT;
        }

        if (index - segment_start == 2u &&
            path[segment_start] == '.' &&
            path[segment_start + 1u] == '.') {
            return PL_PROJECT_PATH_TRAVERSAL;
        }

        segment_start = index + 1u;
    }

    return PL_PROJECT_PATH_VALID;
}

const char *pl_project_path_status_name(pl_project_path_status status)
{
    switch (status) {
    case PL_PROJECT_PATH_VALID:
        return "valid";
    case PL_PROJECT_PATH_EMPTY:
        return "empty";
    case PL_PROJECT_PATH_TOO_LONG:
        return "too-long";
    case PL_PROJECT_PATH_ABSOLUTE:
        return "absolute";
    case PL_PROJECT_PATH_TRAVERSAL:
        return "traversal";
    case PL_PROJECT_PATH_INVALID_CHARACTER:
        return "invalid-character";
    case PL_PROJECT_PATH_INVALID_SEGMENT:
        return "invalid-segment";
    default:
        return "unknown";
    }
}
