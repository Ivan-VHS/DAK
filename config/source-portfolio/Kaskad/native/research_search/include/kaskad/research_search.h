#ifndef KASKAD_RESEARCH_SEARCH_H
#define KASKAD_RESEARCH_SEARCH_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define KASKAD_SEARCH_PATH_CAP 512u
#define KASKAD_SEARCH_QUERY_CAP 257u
#define KASKAD_SEARCH_SNIPPET_CAP 1025u
#define KASKAD_SEARCH_LINE_CAP 4096u
#define KASKAD_SEARCH_MAX_HITS 512u
typedef enum kaskad_search_result { KASKAD_SEARCH_OK=0, KASKAD_SEARCH_INVALID_ARGUMENT, KASKAD_SEARCH_OPEN_FAILED, KASKAD_SEARCH_READ_FAILED, KASKAD_SEARCH_BUFFER_TOO_SMALL } kaskad_search_result;
typedef struct kaskad_search_hit { char path[KASKAD_SEARCH_PATH_CAP]; char snippet[KASKAD_SEARCH_SNIPPET_CAP]; uint64_t line_number; } kaskad_search_hit;
typedef struct kaskad_search_summary { size_t total_hits; size_t stored_hits; uint64_t lines_read; uint64_t overlong_lines_skipped; } kaskad_search_summary;
/* Explicit-file, offline search. ASCII matching is case-insensitive; non-ASCII UTF-8 is byte-exact. */
kaskad_search_result kaskad_search_file(const char *path,const char *query,kaskad_search_hit *hits,size_t capacity,kaskad_search_summary *summary,char *error_text,size_t error_capacity);
const char *kaskad_search_result_name(kaskad_search_result result);
#ifdef __cplusplus
}
#endif
#endif
