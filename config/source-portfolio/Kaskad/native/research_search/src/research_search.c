#include "kaskad/research_search.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#endif

static size_t bounded_length(const char *value, size_t capacity)
{
    size_t length = 0u;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static void set_error(char *destination, size_t capacity, const char *message)
{
    if (destination != NULL && capacity != 0u) {
        (void)snprintf(destination, capacity, "%s", message);
    }
}

static int contains_folded_ascii(const char *text, const char *query)
{
    size_t index;
    if (text == NULL || query == NULL) return 0;
    for (index = 0u; text[index] != '\0'; ++index) {
        size_t query_index;
        for (query_index = 0u; query[query_index] != '\0'; ++query_index) {
            const unsigned char left = (unsigned char)text[index + query_index];
            const unsigned char right = (unsigned char)query[query_index];
            if (left == 0u) break;
            if (left < 0x80u && right < 0x80u) {
                if (tolower(left) != tolower(right)) break;
            } else if (left != right) {
                break;
            }
        }
        if (query[query_index] == '\0') return 1;
    }
    return 0;
}

static FILE *open_utf8_read(const char *path)
{
#ifdef _WIN32
    wchar_t wide_path[KASKAD_SEARCH_PATH_CAP];
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1,
                            wide_path, (int)(sizeof(wide_path) / sizeof(wide_path[0]))) <= 0) {
        return NULL;
    }
    {
        FILE *file = NULL;
        if (_wfopen_s(&file, wide_path, L"rb") != 0) return NULL;
        return file;
    }
#else
    return fopen(path, "rb");
#endif
}

kaskad_search_result kaskad_search_file(
    const char *path,
    const char *query,
    kaskad_search_hit *hits,
    size_t capacity,
    kaskad_search_summary *summary,
    char *error,
    size_t error_capacity)
{
    FILE *file;
    char line[KASKAD_SEARCH_LINE_CAP + 2u];
    size_t query_length;
    size_t path_length;
    size_t found = 0u;
    uint64_t number = 0u;

    if (summary == NULL || (hits == NULL && capacity != 0u)) {
        set_error(error, error_capacity, "Invalid output arguments.");
        return KASKAD_SEARCH_INVALID_ARGUMENT;
    }
    memset(summary, 0, sizeof(*summary));
    set_error(error, error_capacity, "");
    path_length = bounded_length(path, KASKAD_SEARCH_PATH_CAP);
    query_length = bounded_length(query, KASKAD_SEARCH_QUERY_CAP);
    if (path_length == 0u || path_length >= KASKAD_SEARCH_PATH_CAP ||
        query_length == 0u || query_length >= KASKAD_SEARCH_QUERY_CAP) {
        set_error(error, error_capacity, "Path and query must be non-empty and within limits.");
        return KASKAD_SEARCH_INVALID_ARGUMENT;
    }

    file = open_utf8_read(path);
    if (file == NULL) {
        set_error(error, error_capacity, "Could not open selected file.");
        return KASKAD_SEARCH_OPEN_FAILED;
    }

    while (fgets(line, (int)sizeof(line), file) != NULL) {
        size_t length;
        ++number;
        ++summary->lines_read;
        length = strlen(line);
        if (length != 0u && line[length - 1u] != '\n' && !feof(file)) {
            int character;
            while ((character = fgetc(file)) != EOF && character != '\n') {}
            ++summary->overlong_lines_skipped;
            continue;
        }
        while (length != 0u &&
               (line[length - 1u] == '\n' || line[length - 1u] == '\r')) {
            line[--length] = '\0';
        }
        if (contains_folded_ascii(line, query)) {
            if (hits != NULL && found < capacity) {
                kaskad_search_hit *hit = &hits[found];
                memset(hit, 0, sizeof(*hit));
                (void)snprintf(hit->path, sizeof(hit->path), "%s", path);
                (void)snprintf(hit->snippet, sizeof(hit->snippet), "%s", line);
                hit->line_number = number;
            }
            ++found;
        }
    }

    if (ferror(file)) {
        (void)fclose(file);
        summary->total_hits = found;
        summary->stored_hits = hits != NULL ? (found < capacity ? found : capacity) : 0u;
        set_error(error, error_capacity, "Read error while scanning file.");
        return KASKAD_SEARCH_READ_FAILED;
    }
    (void)fclose(file);
    summary->total_hits = found;
    summary->stored_hits = hits != NULL ? (found < capacity ? found : capacity) : 0u;
    if (hits != NULL && found > capacity) {
        set_error(error, error_capacity, "Result buffer is too small; full match count is in summary.");
        return KASKAD_SEARCH_BUFFER_TOO_SMALL;
    }
    return KASKAD_SEARCH_OK;
}

const char *kaskad_search_result_name(kaskad_search_result result)
{
    switch (result) {
        case KASKAD_SEARCH_OK: return "ok";
        case KASKAD_SEARCH_INVALID_ARGUMENT: return "invalid-argument";
        case KASKAD_SEARCH_OPEN_FAILED: return "open-failed";
        case KASKAD_SEARCH_READ_FAILED: return "read-failed";
        case KASKAD_SEARCH_BUFFER_TOO_SMALL: return "buffer-too-small";
        default: return "unknown";
    }
}
