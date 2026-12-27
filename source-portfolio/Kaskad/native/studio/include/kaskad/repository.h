#ifndef KASKAD_STUDIO_REPOSITORY_H
#define KASKAD_STUDIO_REPOSITORY_H

#include <stddef.h>
#include <stdint.h>
#include <wchar.h>

#include "kaskad/research_search.h"

#ifdef __cplusplus
extern "C" {
#endif

#define KS_REPOSITORY_FILE_CAP 4096u
#define KS_REPOSITORY_PATH_CAP 1024u
#define KS_REPOSITORY_RELATIVE_CAP 512u
#define KS_REPOSITORY_DEPTH_CAP 16u
#define KS_REPOSITORY_FILE_SIZE_CAP (4u * 1024u * 1024u)
#define KS_REPOSITORY_SEARCH_HITS 256u

typedef struct ks_repository_file {
    wchar_t full_path[KS_REPOSITORY_PATH_CAP];
    wchar_t relative_path[KS_REPOSITORY_RELATIVE_CAP];
    uint64_t size_bytes;
    unsigned is_directory;
} ks_repository_file;

typedef struct ks_repository_scan_result {
    size_t files_found;
    size_t files_stored;
    size_t directories_skipped;
    size_t oversized_files_skipped;
    size_t unsupported_files_skipped;
    int truncated;
} ks_repository_scan_result;

typedef struct ks_repository_search_result {
    size_t total_hits;
    size_t files_scanned;
    size_t files_skipped;
    size_t stored_hits;
    int truncated;
} ks_repository_search_result;

int ks_repository_file_allowed(const char *relative_path);
int ks_repository_directory_excluded(const char *name);
int ks_repository_scan(const wchar_t *root,
                       ks_repository_file *files,
                       size_t capacity,
                       ks_repository_scan_result *result);
int ks_repository_search(const ks_repository_file *files,
                         size_t file_count,
                         const char *query,
                         kaskad_search_hit *hits,
                         size_t hit_capacity,
                         ks_repository_search_result *result,
                         char *error_text,
                         size_t error_capacity);

#ifdef __cplusplus
}
#endif

#endif
