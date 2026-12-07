#ifndef DAK_KAVUN_VISION_SEARCH_H
#define DAK_KAVUN_VISION_SEARCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_KAVUN_SEARCH_MAX_CANDIDATES 32U
#define DAK_KAVUN_SEARCH_MAX_PROVIDER_ID 64U
#define DAK_KAVUN_SEARCH_MAX_TITLE 256U
#define DAK_KAVUN_SEARCH_MAX_URL 2048U
#define DAK_KAVUN_SEARCH_MAX_SIMILARITY 1000U

typedef enum dak_kavun_search_mode {
    DAK_KAVUN_SEARCH_DISABLED = 0,
    DAK_KAVUN_SEARCH_TEXT_QUERY = 1,
    DAK_KAVUN_SEARCH_REVERSE_IMAGE = 2
} dak_kavun_search_mode;

typedef struct dak_kavun_search_preferences {
    bool automatic_on_open;
    bool network_allowed;
    bool derived_preview_upload_allowed;
    /* Set only after the adapter has resized and stripped EXIF/GPS metadata. */
    bool sanitized_preview_available;
    bool local_description_available;
} dak_kavun_search_preferences;

typedef struct dak_kavun_search_plan {
    dak_kavun_search_mode mode;
    bool upload_derived_preview;
    bool upload_original_photo;
} dak_kavun_search_plan;

typedef struct dak_kavun_search_candidate {
    const char *provider_id;
    const char *title;
    const char *image_url;
    const char *source_url;
    uint16_t similarity_permille;
} dak_kavun_search_candidate;

/*
 * Resolve the query mode from explicit user preferences and local preview readiness.
 *
 * The output is initialized to a disabled plan before evaluation. A true
 * return value means the arguments were valid, not that a provider is ready.
 * The original photograph is never included in the upload plan. The core trusts the caller's sanitized-preview readiness assertion; it does not inspect image bytes or EXIF metadata.
 */
bool dak_kavun_search_build_plan(
    const dak_kavun_search_preferences *preferences,
    dak_kavun_search_plan *plan
);

/*
 * Validate a provider result before it is offered to the viewer.
 * Strings must be valid NUL-terminated UTF-8 supplied by the caller.
 * Only HTTPS image/source URLs and bounded metadata are accepted.
 */
bool dak_kavun_search_candidate_valid(
    const dak_kavun_search_candidate *candidate
);

/*
 * Validate and stably sort a candidate array by descending similarity.
 * Returns false without modifying the array if the count, pointer or any
 * candidate is invalid. Equal-scoring candidates retain their input order.
 */
bool dak_kavun_search_sort_candidates(
    dak_kavun_search_candidate *candidates,
    size_t count
);

#ifdef __cplusplus
}
#endif

#endif
