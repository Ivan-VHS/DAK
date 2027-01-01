#include "oplague_archive_guard.h"

static int is_ascii_letter(unsigned char value)
{
    return (value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
           (value >= (unsigned char)'A' && value <= (unsigned char)'Z');
}

static int component_is_dot_or_dotdot(const char *path, size_t start, size_t length)
{
    return (length == 1u && path[start] == '.') ||
           (length == 2u && path[start] == '.' && path[start + 1u] == '.');
}

int oplague_archive_entry_check(
    const char *path,
    size_t path_length,
    uint64_t uncompressed_size,
    uint64_t total_uncompressed_before,
    uint64_t max_entry_size,
    uint64_t max_total_size,
    uint32_t entry_index,
    uint32_t max_entries
)
{
    size_t index;
    size_t component_start = 0u;

    if (path == NULL || max_entry_size == 0u || max_total_size == 0u ||
        max_entries == 0u) {
        return 1;
    }
    if (path_length == 0u || path_length > OPLAGUE_ARCHIVE_PATH_MAX_BYTES) {
        return 2;
    }
    if (path[0] == '/' || path[0] == '\\' ||
        (path_length >= 2u && is_ascii_letter((unsigned char)path[0]) && path[1] == ':')) {
        return 3;
    }
    if (entry_index >= max_entries) {
        return 6;
    }
    if (uncompressed_size > max_entry_size) {
        return 7;
    }
    if (total_uncompressed_before > max_total_size ||
        uncompressed_size > max_total_size - total_uncompressed_before) {
        return 8;
    }

    for (index = 0u; index < path_length; ++index) {
        const unsigned char value = (unsigned char)path[index];
        if (value == 0u || value < 0x20u || value == 0x7fu || value == (unsigned char)'\\' ||
            value == (unsigned char)':') {
            return 5;
        }
        if (value == (unsigned char)'/') {
            const size_t component_length = index - component_start;
            if (component_length == 0u || component_is_dot_or_dotdot(path, component_start, component_length)) {
                return 4;
            }
            component_start = index + 1u;
        }
    }

    /* A final slash is allowed for a directory entry; an empty interior component is not. */
    if (component_start < path_length) {
        const size_t component_length = path_length - component_start;
        if (component_is_dot_or_dotdot(path, component_start, component_length)) {
            return 4;
        }
    } else if (path_length == 1u) {
        return 4;
    }

    return 0;
}