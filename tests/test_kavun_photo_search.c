#include "dak/kavun/photo_search.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static DakKavunPhotoSearchInput make_input(
    const uint8_t *bytes,
    size_t size,
    uint32_t consent
)
{
    DakKavunPhotoSearchInput input;
    memset(&input, 0, sizeof(input));
    input.struct_size = (uint32_t)sizeof(input);
    input.abi_major = DAK_KAVUN_PHOTO_SEARCH_ABI_MAJOR;
    input.abi_minor = DAK_KAVUN_PHOTO_SEARCH_ABI_MINOR;
    input.consent_granted = consent;
    input.max_results = 5U;
    input.image_format = DAK_KAVUN_PHOTO_FORMAT_JPEG;
    input.image_bytes = bytes;
    input.image_size = size;
    return input;
}

static void test_request_requires_explicit_consent(void)
{
    const uint8_t bytes[] = {0x61U, 0x62U, 0x63U};
    DakKavunPhotoSearchInput input = make_input(bytes, sizeof(bytes), 0U);
    char output[256];
    size_t required = 0U;

    assert(dak_kavun_photo_search_build_request(
        &input, output, sizeof(output), &required
    ) == DAK_KAVUN_PHOTO_SEARCH_CONSENT_REQUIRED);
    assert(required == 0U);
    assert(output[0] == '\0');
}

static void test_request_encodes_image_and_web_detection_feature(void)
{
    const uint8_t bytes[] = {0x61U, 0x62U, 0x63U};
    DakKavunPhotoSearchInput input = make_input(bytes, sizeof(bytes), 1U);
    char output[512];
    size_t required = 0U;

    assert(dak_kavun_photo_search_build_request(
        &input, output, sizeof(output), &required
    ) == DAK_KAVUN_PHOTO_SEARCH_OK);
    assert(required == strlen(output) + 1U);
    assert(strstr(output, "\"content\":\"YWJj\"") != NULL);
    assert(strstr(output, "\"type\":\"WEB_DETECTION\"") != NULL);
    assert(strstr(output, "\"maxResults\":5") != NULL);
    assert(strstr(output, "https://") == NULL);
}

static void test_request_reports_required_capacity(void)
{
    const uint8_t bytes[] = {0x01U, 0x02U, 0x03U, 0x04U};
    DakKavunPhotoSearchInput input = make_input(bytes, sizeof(bytes), 1U);
    char output[8];
    size_t required = 0U;

    assert(dak_kavun_photo_search_build_request(
        &input, output, sizeof(output), &required
    ) == DAK_KAVUN_PHOTO_SEARCH_BUFFER_TOO_SMALL);
    assert(required > sizeof(output));
    assert(output[0] == '\0');
}

static void test_request_rejects_oversized_images(void)
{
    uint8_t placeholder = 0U;
    DakKavunPhotoSearchInput input = make_input(
        &placeholder,
        (size_t)DAK_KAVUN_PHOTO_SEARCH_MAX_IMAGE_BYTES + 1U,
        1U
    );
    size_t required = 0U;

    assert(dak_kavun_photo_search_build_request(
        &input, NULL, 0U, &required
    ) == DAK_KAVUN_PHOTO_SEARCH_IMAGE_TOO_LARGE);
    assert(required == 0U);
}

static void test_request_rejects_invalid_format_and_abi(void)
{
    const uint8_t bytes[] = {0x01U};
    DakKavunPhotoSearchInput input = make_input(bytes, sizeof(bytes), 1U);
    size_t required = 0U;

    input.image_format = 99U;
    assert(dak_kavun_photo_search_build_request(
        &input, NULL, 0U, &required
    ) == DAK_KAVUN_PHOTO_SEARCH_INVALID_ARGUMENT);

    input.image_format = DAK_KAVUN_PHOTO_FORMAT_JPEG;
    input.abi_major = 99U;
    assert(dak_kavun_photo_search_build_request(
        &input, NULL, 0U, &required
    ) == DAK_KAVUN_PHOTO_SEARCH_ABI_MISMATCH);
}

static void test_response_prioritizes_visual_matches_and_deduplicates(void)
{
    static const char json[] =
        "{\"responses\":[{\"webDetection\":{"
        "\"bestGuessLabels\":[{\"label\":\"Old camera\"}],"
        "\"fullMatchingImages\":[{\"url\":\"https://images.example/exact.jpg\"}],"
        "\"partialMatchingImages\":["
            "{\"url\":\"https://images.example/partial.jpg\"},"
            "{\"url\":\"https://images.example/visual.jpg\"}],"
        "\"visuallySimilarImages\":["
            "{\"url\":\"https://images.example/visual.jpg\"},"
            "{\"url\":\"https://images.example/similar.jpg\"},"
            "{\"url\":\"http://insecure.example/photo.jpg\"},"
            "{\"url\":\"javascript:alert(1)\"}]"
        "}}]}";
    DakKavunPhotoSearchResponse response;

    assert(dak_kavun_photo_search_parse_response(
        json, sizeof(json) - 1U, &response
    ) == DAK_KAVUN_PHOTO_SEARCH_OK);
    assert(response.struct_size == sizeof(response));
    assert(response.result_count == 4U);
    assert(strcmp(response.best_guess_label, "Old camera") == 0);
    assert(response.results[0].match_kind == DAK_KAVUN_PHOTO_MATCH_VISUALLY_SIMILAR);
    assert(strcmp(response.results[0].image_url,
                  "https://images.example/visual.jpg") == 0);
    assert(response.results[1].match_kind == DAK_KAVUN_PHOTO_MATCH_VISUALLY_SIMILAR);
    assert(strcmp(response.results[1].image_url,
                  "https://images.example/similar.jpg") == 0);
    assert(response.results[2].match_kind == DAK_KAVUN_PHOTO_MATCH_PARTIAL);
    assert(response.results[3].match_kind == DAK_KAVUN_PHOTO_MATCH_EXACT);
}

static void test_response_decodes_unicode_label(void)
{
    static const char json[] =
        "{\"responses\":[{\"webDetection\":{"
        "\"bestGuessLabels\":[{\"label\":\"\\u0424\\u043e\\u0442\\u043e\"}],"
        "\"visuallySimilarImages\":[{\"url\":\"https://cdn.example/photo.jpg\"}]"
        "}}]}";
    DakKavunPhotoSearchResponse response;

    assert(dak_kavun_photo_search_parse_response(
        json, sizeof(json) - 1U, &response
    ) == DAK_KAVUN_PHOTO_SEARCH_OK);
    assert(strcmp(response.best_guess_label, "Фото") == 0);
}

static void test_response_handles_no_matches_and_malformed_json(void)
{
    static const char empty_json[] =
        "{\"responses\":[{\"webDetection\":{\"visuallySimilarImages\":[]}}]}";
    static const char malformed_json[] = "{\"responses\":[";
    DakKavunPhotoSearchResponse response;

    assert(dak_kavun_photo_search_parse_response(
        empty_json, sizeof(empty_json) - 1U, &response
    ) == DAK_KAVUN_PHOTO_SEARCH_NO_RESULTS);
    assert(response.result_count == 0U);
    assert(dak_kavun_photo_search_parse_response(
        malformed_json, sizeof(malformed_json) - 1U, &response
    ) == DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE);
}

static void test_status_names_are_stable(void)
{
    assert(strcmp(
        dak_kavun_photo_search_status_name(DAK_KAVUN_PHOTO_SEARCH_OK),
        "ok"
    ) == 0);
    assert(strcmp(
        dak_kavun_photo_search_status_name(DAK_KAVUN_PHOTO_SEARCH_CONSENT_REQUIRED),
        "explicit photo-search consent is required"
    ) == 0);
    assert(strcmp(
        dak_kavun_photo_search_status_name((DakKavunPhotoSearchStatus)999),
        "unknown photo-search status"
    ) == 0);
}

int main(void)
{
    test_request_requires_explicit_consent();
    test_request_encodes_image_and_web_detection_feature();
    test_request_reports_required_capacity();
    test_request_rejects_oversized_images();
    test_request_rejects_invalid_format_and_abi();
    test_response_prioritizes_visual_matches_and_deduplicates();
    test_response_decodes_unicode_label();
    test_response_handles_no_matches_and_malformed_json();
    test_status_names_are_stable();
    puts("Kavun photo search contract tests passed.");
    return 0;
}
