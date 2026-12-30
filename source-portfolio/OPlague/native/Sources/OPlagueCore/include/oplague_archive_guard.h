#ifndef OPLAGUE_ARCHIVE_GUARD_H
#define OPLAGUE_ARCHIVE_GUARD_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPLAGUE_ARCHIVE_PATH_MAX_BYTES 4096u

/* Return codes: 0 valid; 1 invalid arguments; 2 path length; 3 absolute path;
 * 4 traversal/empty component; 5 unsupported path byte; 6 entry count;
 * 7 per-entry size; 8 aggregate size. */
int oplague_archive_entry_check(
    const char *path,
    size_t path_length,
    uint64_t uncompressed_size,
    uint64_t total_uncompressed_before,
    uint64_t max_entry_size,
    uint64_t max_total_size,
    uint32_t entry_index,
    uint32_t max_entries
);

#ifdef __cplusplus
}
#endif

#endif