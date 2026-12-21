#ifndef DAK_KAVUN_PHOTO_SEARCH_H
#define DAK_KAVUN_PHOTO_SEARCH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_KAVUN_PHOTO_SEARCH_ABI_MAJOR 1U
#define DAK_KAVUN_PHOTO_SEARCH_ABI_MINOR 0U
#define DAK_KAVUN_PHOTO_SEARCH_MAX_IMAGE_BYTES (4U * 1024U * 1024U)
#define DAK_KAVUN_PHOTO_SEARCH_MAX_RESULTS 8U
#define DAK_KAVUN_PHOTO_SEARCH_MAX_URL_BYTES 2048U
#define DAK_KAVUN_PHOTO_SEARCH_MAX_LABEL_BYTES 256U
#define DAK_KAVUN_PHOTO_SEARCH_MAX_RESPONSE_BYTES (1024U * 1024U)

#define DAK_KAVUN_PHOTO_SEARCH_ENDPOINT \
    "https://vision.googleapis.com/v1/images:annotate"

typedef enum DakKavunPhotoSearchStatus {
    DAK_KAVUN_PHOTO_SEARCH_OK = 0,
    DAK_KAVUN_PHOTO_SEARCH_INVALID_ARGUMENT,
    DAK_KAVUN_PHOTO_SEARCH_ABI_MISMATCH,
    DAK_KAVUN_PHOTO_SEARCH_CONSENT_REQUIRED,
    DAK_KAVUN_PHOTO_SEARCH_IMAGE_TOO_LARGE,
    DAK_KAVUN_PHOTO_SEARCH_BUFFER_TOO_SMALL,
    DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE,
    DAK_KAVUN_PHOTO_SEARCH_NO_RESULTS
} DakKavunPhotoSearchStatus;

typedef enum DakKavunPhotoFormat {
    DAK_KAVUN_PHOTO_FORMAT_JPEG = 1,
    DAK_KAVUN_PHOTO_FORMAT_PNG = 2
} DakKavunPhotoFormat;

typedef enum DakKavunPhotoMatchKind {
    DAK_KAVUN_PHOTO_MATCH_VISUALLY_SIMILAR = 1,
    DAK_KAVUN_PHOTO_MATCH_PARTIAL = 2,
    DAK_KAVUN_PHOTO_MATCH_EXACT = 3
} DakKavunPhotoMatchKind;

/*
 * Input must refer to a resized, metadata-stripped JPEG or PNG prepared by
 * Kavun. The original library file is never modified by this module.
 */
typedef struct DakKavunPhotoSearchInput {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t consent_granted;
    uint32_t max_results;
    uint32_t image_format;
    uint32_t reserved;
    const uint8_t *image_bytes;
    size_t image_size;
} DakKavunPhotoSearchInput;

typedef struct DakKavunPhotoSearchResult {
    uint32_t struct_size;
    uint32_t match_kind;
    char image_url[DAK_KAVUN_PHOTO_SEARCH_MAX_URL_BYTES];
} DakKavunPhotoSearchResult;

typedef struct DakKavunPhotoSearchResponse {
    uint32_t struct_size;
    uint32_t result_count;
    char best_guess_label[DAK_KAVUN_PHOTO_SEARCH_MAX_LABEL_BYTES];
    DakKavunPhotoSearchResult results[DAK_KAVUN_PHOTO_SEARCH_MAX_RESULTS];
} DakKavunPhotoSearchResponse;

/*
 * Builds the JSON body for POST /v1/images:annotate.
 *
 * consent_granted must be set by an explicit user action. The function does
 * not access the network or read credentials. required_capacity_out receives
 * the number of bytes required, including the trailing NUL.
 */
DakKavunPhotoSearchStatus dak_kavun_photo_search_build_request(
    const DakKavunPhotoSearchInput *input,
    char *output,
    size_t output_capacity,
    size_t *required_capacity_out
);

/*
 * Parses the first response's WEB_DETECTION payload. Results are ordered:
 * visually similar, partial matches, then exact matches. Only HTTPS image
 * URLs are returned. API relevance scores are intentionally not exposed.
 */
DakKavunPhotoSearchStatus dak_kavun_photo_search_parse_response(
    const char *response_json,
    size_t response_size,
    DakKavunPhotoSearchResponse *response_out
);

const char *dak_kavun_photo_search_status_name(
    DakKavunPhotoSearchStatus status
);

#ifdef __cplusplus
}
#endif

#endif
