#include "ivh/function_access.h"
#include "kaskad/research_search.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int fa_project_action_available(const char *id)
{
    return id != NULL && strcmp(id, "document-search") == 0;
}

fa_action_result fa_project_action(const char *id, const char *request,
                                   char *output, size_t output_capacity)
{
    char path[KASKAD_SEARCH_PATH_CAP];
    const char *separator;
    const char *query;
    kaskad_search_hit *hits;
    kaskad_search_summary summary;
    kaskad_search_result result;
    size_t path_length;
    size_t index;
    size_t used;

    if (id == NULL || request == NULL || output == NULL || output_capacity == 0u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (strcmp(id, "document-search") != 0) {
        return FA_ACTION_NOT_AVAILABLE;
    }
    output[0] = '\0';
    separator = strchr(request, '\n');
    if (separator == NULL) {
        (void)snprintf(output, output_capacity,
            "Usage: run document-search \"path/to/document.md\" \"query\". "
            "In the native C interface, separate path and query with a newline.");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    path_length = (size_t)(separator - request);
    query = separator + 1;
    if (path_length == 0u || path_length >= sizeof(path) || query[0] == '\0') {
        (void)snprintf(output, output_capacity, "A bounded file path and non-empty search query are required.");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    memcpy(path, request, path_length);
    path[path_length] = '\0';

    hits = (kaskad_search_hit *)calloc(16u, sizeof(*hits));
    if (hits == NULL) {
        (void)snprintf(output, output_capacity, "Cannot allocate bounded search results.");
        return FA_ACTION_FAILED;
    }
    memset(&summary, 0, sizeof(summary));
    result = kaskad_search_file(path, query, hits, 16u, &summary,
                                output, output_capacity);
    if (result != KASKAD_SEARCH_OK) {
        if (output[0] == '\0') {
            (void)snprintf(output, output_capacity, "Search failed: %s",
                           kaskad_search_result_name(result));
        }
        free(hits);
        return FA_ACTION_FAILED;
    }

    (void)snprintf(output, output_capacity,
        "Offline single-file search: %s\nQuery: %s\nMatches: %zu (stored: %zu)\n",
        path, query, summary.total_hits, summary.stored_hits);
    for (index = 0u; index < summary.stored_hits && index < 16u; ++index) {
        used = strlen(output);
        if (used >= output_capacity) {
            free(hits);
            return FA_ACTION_BUFFER_TOO_SMALL;
        }
        (void)snprintf(output + used, output_capacity - used,
            "\n%llu: %s\n%s\n",
            (unsigned long long)hits[index].line_number,
            hits[index].path, hits[index].snippet);
    }
    if (summary.total_hits > summary.stored_hits) {
        used = strlen(output);
        if (used < output_capacity) {
            (void)snprintf(output + used, output_capacity - used,
                "\nOnly the first %zu hits are displayed.", summary.stored_hits);
        }
    }
    free(hits);
    return FA_ACTION_OK;
}
