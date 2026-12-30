#include "kaskad/repository.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef struct ks_scan_context {
    ks_repository_file *files;
    size_t capacity;
    ks_repository_scan_result *result;
} ks_scan_context;

static int wide_to_utf8(const wchar_t *source, char *destination, int capacity)
{
    if (source == NULL || destination == NULL || capacity <= 0) return 0;
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, source, -1,
                               destination, capacity, NULL, NULL);
}

static int append_file(ks_scan_context *context,
                       const wchar_t *root,
                       const wchar_t *relative,
                       const WIN32_FIND_DATAW *data)
{
    wchar_t full_path[KS_REPOSITORY_PATH_CAP];
    char relative_utf8[KS_REPOSITORY_RELATIVE_CAP * 4u];
    ULARGE_INTEGER size;
    int written;
    DWORD attributes;

    if (context == NULL || root == NULL || relative == NULL || data == NULL) {
        return 0;
    }
    size.HighPart = data->nFileSizeHigh;
    size.LowPart = data->nFileSizeLow;
    if (size.QuadPart > (ULONGLONG)KS_REPOSITORY_FILE_SIZE_CAP) {
        ++context->result->oversized_files_skipped;
        return 1;
    }
    if (!wide_to_utf8(relative, relative_utf8, (int)sizeof(relative_utf8)) ||
        !ks_repository_file_allowed(relative_utf8)) {
        ++context->result->unsupported_files_skipped;
        return 1;
    }
    if (context->result->files_stored >= context->capacity) {
        context->result->truncated = 1;
        return 0;
    }

    written = swprintf(full_path, KS_REPOSITORY_PATH_CAP,
                       L"%ls\\%ls", root, relative);
    if (written <= 0 || (size_t)written >= KS_REPOSITORY_PATH_CAP) {
        ++context->result->unsupported_files_skipped;
        return 1;
    }
    attributes = GetFileAttributesW(full_path);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0u ||
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u) {
        ++context->result->unsupported_files_skipped;
        return 1;
    }

    {
        ks_repository_file *entry =
            &context->files[context->result->files_stored];
        (void)wcsncpy(entry->full_path, full_path,
                      KS_REPOSITORY_PATH_CAP - 1u);
        entry->full_path[KS_REPOSITORY_PATH_CAP - 1u] = L'\0';
        (void)wcsncpy(entry->relative_path, relative,
                      KS_REPOSITORY_RELATIVE_CAP - 1u);
        entry->relative_path[KS_REPOSITORY_RELATIVE_CAP - 1u] = L'\0';
        entry->size_bytes = (uint64_t)size.QuadPart;
        entry->is_directory = 0u;
    }
    ++context->result->files_found;
    ++context->result->files_stored;
    return 1;
}

static int scan_directory(ks_scan_context *context,
                          const wchar_t *root,
                          const wchar_t *relative,
                          size_t depth)
{
    wchar_t pattern[KS_REPOSITORY_PATH_CAP * 2u];
    WIN32_FIND_DATAW data;
    HANDLE search;
    int written;

    if (context == NULL || root == NULL || relative == NULL ||
        depth > KS_REPOSITORY_DEPTH_CAP) {
        return 0;
    }
    written = relative[0] == L'\0'
        ? swprintf(pattern, sizeof(pattern) / sizeof(pattern[0]),
                   L"%ls\\*", root)
        : swprintf(pattern, sizeof(pattern) / sizeof(pattern[0]),
                   L"%ls\\%ls\\*", root, relative);
    if (written <= 0 || (size_t)written >= sizeof(pattern) / sizeof(pattern[0])) {
        ++context->result->directories_skipped;
        return 1;
    }

    search = FindFirstFileW(pattern, &data);
    if (search == INVALID_HANDLE_VALUE) {
        ++context->result->directories_skipped;
        return 1;
    }

    do {
        wchar_t child_relative[KS_REPOSITORY_RELATIVE_CAP];
        char child_utf8[KS_REPOSITORY_RELATIVE_CAP * 4u];
        const int is_directory =
            (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0u;
        int child_written;

        if (wcscmp(data.cFileName, L".") == 0 ||
            wcscmp(data.cFileName, L"..") == 0) {
            continue;
        }
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u) {
            ++context->result->directories_skipped;
            continue;
        }

        child_written = relative[0] == L'\0'
            ? swprintf(child_relative,
                       sizeof(child_relative) / sizeof(child_relative[0]),
                       L"%ls", data.cFileName)
            : swprintf(child_relative,
                       sizeof(child_relative) / sizeof(child_relative[0]),
                       L"%ls\\%ls", relative, data.cFileName);
        if (child_written <= 0 ||
            (size_t)child_written >= sizeof(child_relative) / sizeof(child_relative[0])) {
            ++context->result->unsupported_files_skipped;
            continue;
        }

        if (is_directory) {
            if (!wide_to_utf8(data.cFileName, child_utf8,
                              (int)sizeof(child_utf8)) ||
                ks_repository_directory_excluded(child_utf8)) {
                ++context->result->directories_skipped;
                continue;
            }
            if (depth >= KS_REPOSITORY_DEPTH_CAP ||
                !scan_directory(context, root, child_relative, depth + 1u)) {
                if (context->result->truncated) break;
            }
        } else {
            if (!append_file(context, root, child_relative, &data)) {
                break;
            }
        }
    } while (FindNextFileW(search, &data) != 0);

    FindClose(search);
    return !context->result->truncated;
}

static int compare_repo_files(const void *left, const void *right)
{
    const ks_repository_file *a = (const ks_repository_file *)left;
    const ks_repository_file *b = (const ks_repository_file *)right;
    return _wcsicmp(a->relative_path, b->relative_path);
}

int ks_repository_scan(const wchar_t *root,
                       ks_repository_file *files,
                       size_t capacity,
                       ks_repository_scan_result *result)
{
    ks_scan_context context;
    DWORD attributes;

    if (root == NULL || files == NULL || capacity == 0u || result == NULL) {
        return 0;
    }
    memset(result, 0, sizeof(*result));
    attributes = GetFileAttributesW(root);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0u ||
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u) {
        return 0;
    }
    context.files = files;
    context.capacity = capacity;
    context.result = result;
    if (!scan_directory(&context, root, L"", 0u) && !result->truncated) {
        return 0;
    }
    qsort(files, result->files_stored, sizeof(files[0]), compare_repo_files);
    return 1;
}

int ks_repository_search(const ks_repository_file *files,
                         size_t file_count,
                         const char *query,
                         kaskad_search_hit *hits,
                         size_t hit_capacity,
                         ks_repository_search_result *result,
                         char *error_text,
                         size_t error_capacity)
{
    size_t index;
    size_t query_length;

    if (result == NULL || files == NULL || query == NULL ||
        (hits == NULL && hit_capacity != 0u)) {
        return 0;
    }
    memset(result, 0, sizeof(*result));
    if (error_text != NULL && error_capacity != 0u) error_text[0] = '\0';
    query_length = strlen(query);
    if (query_length == 0u || query_length >= KASKAD_SEARCH_QUERY_CAP ||
        hit_capacity > KS_REPOSITORY_SEARCH_HITS) {
        if (error_text != NULL && error_capacity != 0u) {
            (void)snprintf(error_text, error_capacity,
                "Query must contain 1..256 UTF-8 bytes and hit capacity must be <= %u.",
                (unsigned)KS_REPOSITORY_SEARCH_HITS);
        }
        return 0;
    }

    for (index = 0u; index < file_count; ++index) {
        char path_utf8[KS_REPOSITORY_PATH_CAP * 4u];
        kaskad_search_summary summary;
        kaskad_search_result status;
        kaskad_search_hit local_hits[8];
        size_t stored;
        size_t copy_count;
        size_t copy_index;

        if (files[index].is_directory != 0u ||
            files[index].size_bytes > (uint64_t)KS_REPOSITORY_FILE_SIZE_CAP ||
            !wide_to_utf8(files[index].full_path, path_utf8,
                          (int)sizeof(path_utf8)) ||
            strlen(path_utf8) >= KASKAD_SEARCH_PATH_CAP) {
            ++result->files_skipped;
            continue;
        }

        status = kaskad_search_file(path_utf8, query, local_hits,
                                    sizeof(local_hits) / sizeof(local_hits[0]),
                                    &summary, error_text, error_capacity);
        if (status != KASKAD_SEARCH_OK &&
            status != KASKAD_SEARCH_BUFFER_TOO_SMALL) {
            ++result->files_skipped;
            continue;
        }
        ++result->files_scanned;
        result->total_hits += summary.total_hits;
        stored = summary.stored_hits;
        copy_count = stored;
        if (summary.total_hits > summary.stored_hits) {
            result->truncated = 1;
        }
        if (hits == NULL || result->stored_hits >= hit_capacity) {
            if (summary.total_hits != 0u) result->truncated = 1;
            continue;
        }
        if (copy_count > hit_capacity - result->stored_hits) {
            copy_count = hit_capacity - result->stored_hits;
            result->truncated = 1;
        }
        for (copy_index = 0u; copy_index < copy_count; ++copy_index) {
            hits[result->stored_hits++] = local_hits[copy_index];
        }
        if (result->stored_hits >= hit_capacity &&
            result->total_hits > result->stored_hits) {
            result->truncated = 1;
        }
    }
    return 1;
}

#else

int ks_repository_scan(const wchar_t *root,
                       ks_repository_file *files,
                       size_t capacity,
                       ks_repository_scan_result *result)
{
    (void)root;
    (void)files;
    (void)capacity;
    if (result != NULL) memset(result, 0, sizeof(*result));
    return 0;
}

int ks_repository_search(const ks_repository_file *files,
                         size_t file_count,
                         const char *query,
                         kaskad_search_hit *hits,
                         size_t hit_capacity,
                         ks_repository_search_result *result,
                         char *error_text,
                         size_t error_capacity)
{
    (void)files;
    (void)file_count;
    (void)query;
    (void)hits;
    (void)hit_capacity;
    if (result != NULL) memset(result, 0, sizeof(*result));
    if (error_text != NULL && error_capacity != 0u) {
        (void)snprintf(error_text, error_capacity,
                       "Repository scan is available in the native Win32 Studio build.");
    }
    return 0;
}

#endif
