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
typedef enum vws_image_format { VWS_IMAGE_JPEG=1, VWS_IMAGE_PNG=2, VWS_IMAGE_WEBP=3 } vws_image_format;
typedef struct vws_photo_asset { uint64_t byte_size; uint32_t width; uint32_t height; vws_image_format format; } vws_photo_asset;
typedef enum vws_asset_error { VWS_ASSET_OK=0, VWS_ASSET_NULL_DESCRIPTOR, VWS_ASSET_UNSUPPORTED_FORMAT, VWS_ASSET_EMPTY, VWS_ASSET_TOO_LARGE, VWS_ASSET_DIMENSIONS_TOO_SMALL, VWS_ASSET_DIMENSIONS_TOO_LARGE } vws_asset_error;
/* Validate untrusted image metadata before passing it to a decoder/compositor. */
vws_asset_error vws_validate_photo_asset(const vws_photo_asset *asset);
vws_asset_error vws_validate_garment_asset(const vws_photo_asset *asset);
#ifdef __cplusplus
}
#endif
#endif
