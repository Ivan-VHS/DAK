#ifndef DAK_VWS_PHOTO_ASSET_CONTRACT_H
#define DAK_VWS_PHOTO_ASSET_CONTRACT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VWS_PHOTO_MAX_BYTES (20u * 1024u * 1024u)
#define VWS_GARMENT_MAX_BYTES (12u * 1024u * 1024u)
#define VWS_PHOTO_MIN_WIDTH 480u
#define VWS_PHOTO_MIN_HEIGHT 600u
#define VWS_IMAGE_MAX_SIDE 8192u
#define VWS_IMAGE_MAX_PIXELS (32u * 1024u * 1024u)

typedef enum vws_image_format {
    VWS_IMAGE_JPEG = 1,
    VWS_IMAGE_PNG = 2,
    VWS_IMAGE_WEBP = 3
} vws_image_format;

typedef struct vws_photo_asset {
    uint64_t byte_size;
    uint32_t width;
    uint32_t height;
    vws_image_format format;
} vws_photo_asset;

typedef enum vws_asset_error {
    VWS_ASSET_OK = 0,
    VWS_ASSET_NULL_DESCRIPTOR,
    VWS_ASSET_UNSUPPORTED_FORMAT,
    VWS_ASSET_EMPTY,
    VWS_ASSET_TOO_LARGE,
    VWS_ASSET_DIMENSIONS_TOO_SMALL,
    VWS_ASSET_DIMENSIONS_TOO_LARGE,
    VWS_ASSET_INVALID_AI_CATEGORY,
    VWS_ASSET_INVALID_GARMENT_SOURCE
} vws_asset_error;

typedef enum vws_ai_category {
    VWS_AI_CATEGORY_TOPS = 1,
    VWS_AI_CATEGORY_BOTTOMS = 2,
    VWS_AI_CATEGORY_ONE_PIECES = 3
} vws_ai_category;

typedef enum vws_garment_source {
    VWS_GARMENT_SOURCE_PHOTOGRAPH = 1,
    VWS_GARMENT_SOURCE_CATALOG_SVG_REFERENCE = 2
} vws_garment_source;

typedef struct vws_ai_request {
    vws_photo_asset person;
    vws_photo_asset garment;
    vws_ai_category category;
    vws_garment_source garment_source;
} vws_ai_request;

vws_asset_error vws_validate_photo_asset(const vws_photo_asset *asset);
vws_asset_error vws_validate_garment_asset(const vws_photo_asset *asset);
vws_asset_error vws_validate_ai_request(const vws_ai_request *request);

#ifdef __cplusplus
}
#endif

#endif
