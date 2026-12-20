#include "photo_asset_contract.h"

#include <assert.h>

int main(void)
{
    const vws_photo_asset photo = {1048576u, 1200u, 1800u, VWS_IMAGE_JPEG};
    const vws_photo_asset garment = {262144u, 800u, 900u, VWS_IMAGE_PNG};
    const vws_photo_asset empty = {0u, 1200u, 1800u, VWS_IMAGE_JPEG};
    const vws_photo_asset huge = {VWS_PHOTO_MAX_BYTES + 1u, 1200u, 1800u, VWS_IMAGE_JPEG};
    const vws_photo_asset tiny = {1024u, 320u, 480u, VWS_IMAGE_PNG};
    const vws_photo_asset bad = {1024u, 1200u, 1800u, (vws_image_format)99};
    const vws_photo_asset wide = {1024u, VWS_IMAGE_MAX_SIDE + 1u, 1800u, VWS_IMAGE_WEBP};
    const vws_photo_asset too_many_pixels = {1024u, 6000u, 6000u, VWS_IMAGE_PNG};
    const vws_photo_asset big_garment = {VWS_GARMENT_MAX_BYTES + 1u, 800u, 900u, VWS_IMAGE_PNG};
    const vws_ai_request valid_request = {photo, garment, VWS_AI_CATEGORY_TOPS, VWS_GARMENT_SOURCE_PHOTOGRAPH};
    const vws_ai_request catalog_reference = {photo, garment, VWS_AI_CATEGORY_BOTTOMS, VWS_GARMENT_SOURCE_CATALOG_SVG_REFERENCE};
    const vws_ai_request invalid_category = {photo, garment, (vws_ai_category)99, VWS_GARMENT_SOURCE_PHOTOGRAPH};
    const vws_ai_request invalid_source = {photo, garment, VWS_AI_CATEGORY_TOPS, (vws_garment_source)99};
    const vws_ai_request invalid_person = {tiny, garment, VWS_AI_CATEGORY_BOTTOMS, VWS_GARMENT_SOURCE_PHOTOGRAPH};
    const vws_ai_request invalid_garment = {photo, big_garment, VWS_AI_CATEGORY_ONE_PIECES, VWS_GARMENT_SOURCE_PHOTOGRAPH};

    assert(vws_validate_photo_asset(&photo) == VWS_ASSET_OK);
    assert(vws_validate_garment_asset(&garment) == VWS_ASSET_OK);
    assert(vws_validate_photo_asset(NULL) == VWS_ASSET_NULL_DESCRIPTOR);
    assert(vws_validate_photo_asset(&empty) == VWS_ASSET_EMPTY);
    assert(vws_validate_photo_asset(&huge) == VWS_ASSET_TOO_LARGE);
    assert(vws_validate_photo_asset(&tiny) == VWS_ASSET_DIMENSIONS_TOO_SMALL);
    assert(vws_validate_photo_asset(&bad) == VWS_ASSET_UNSUPPORTED_FORMAT);
    assert(vws_validate_photo_asset(&wide) == VWS_ASSET_DIMENSIONS_TOO_LARGE);
    assert(vws_validate_photo_asset(&too_many_pixels) == VWS_ASSET_DIMENSIONS_TOO_LARGE);
    assert(vws_validate_garment_asset(&big_garment) == VWS_ASSET_TOO_LARGE);

    assert(vws_validate_ai_request(&valid_request) == VWS_ASSET_OK);
    assert(vws_validate_ai_request(&catalog_reference) == VWS_ASSET_OK);
    assert(vws_validate_ai_request(NULL) == VWS_ASSET_NULL_DESCRIPTOR);
    assert(vws_validate_ai_request(&invalid_category) == VWS_ASSET_INVALID_AI_CATEGORY);
    assert(vws_validate_ai_request(&invalid_source) == VWS_ASSET_INVALID_GARMENT_SOURCE);
    assert(vws_validate_ai_request(&invalid_person) == VWS_ASSET_DIMENSIONS_TOO_SMALL);
    assert(vws_validate_ai_request(&invalid_garment) == VWS_ASSET_TOO_LARGE);

    return 0;
}
