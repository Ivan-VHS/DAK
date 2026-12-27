#ifdef NDEBUG
#undef NDEBUG
#endif

#include "kaskad/research_search.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    static kaskad_search_hit hits[4];
    kaskad_search_summary summary;
    char error[256];
    const char *fixture = "kaskad-search-test-fixture.txt";
    FILE *file = NULL;
    kaskad_search_result result;

#ifdef _MSC_VER
    assert(fopen_s(&file, fixture, "wb") == 0);
#else
    file = fopen(fixture, "wb");
#endif
    assert(file != NULL);
    assert(fputs("Theorem K3-001 is an open theorem statement.\n"
                 "K3 arithmetic uses a separately specified canonical layer.\n"
                 "Theorem K3-002 requires independent proof review.\n", file) >= 0);
    assert(fclose(file) == 0);

    result = kaskad_search_file(fixture, "theorem", hits, 4u,
                                &summary, error, sizeof(error));
    assert(result == KASKAD_SEARCH_OK);
    assert(summary.total_hits == 2u && summary.stored_hits == 2u);
    assert(hits[0].line_number == 1u && strstr(hits[0].snippet, "Theorem") != NULL);
    assert(hits[1].line_number == 3u);

    result = kaskad_search_file(fixture, "k3", hits, 1u,
                                &summary, error, sizeof(error));
    assert(result == KASKAD_SEARCH_BUFFER_TOO_SMALL);
    assert(summary.total_hits == 3u && summary.stored_hits == 1u);

    result = kaskad_search_file(fixture, "k3", NULL, 0u,
                                &summary, error, sizeof(error));
    assert(result == KASKAD_SEARCH_OK);
    assert(summary.total_hits == 3u && summary.stored_hits == 0u);

    result = kaskad_search_file("", "x", hits, 4u,
                                &summary, error, sizeof(error));
    assert(result == KASKAD_SEARCH_INVALID_ARGUMENT);
    assert(remove(fixture) == 0);
    return 0;
}
