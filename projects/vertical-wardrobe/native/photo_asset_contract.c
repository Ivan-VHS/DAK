#include "photo_asset_contract.h"
#include <stddef.h>
static bool format_supported(vws_image_format format) {
    return format == VWS_IMAGE_JPEG || format == VWS_IMAGE_PNG || format == VWS_IMAGE_WEBP;
}
static vws_asset_error validate(const vws_photo_asset *asset, uint64_t max_bytes,
                               bool require_photo_dimensions) {
    if (asset == NULL) return VWS_ASSET_NULL_DESCRIPTOR;
    if (!format_supported(asset->format)) return VWS_ASSET_UNSUPPORTED_FORMAT;
    if (asset->byte_size == 0u) return VWS_ASSET_EMPTY;
    if (asset->byte_size > max_bytes) return VWS_ASSET_TOO_LARGE;
    if (asset->width == 0u || asset->height == 0u) return VWS_ASSET_DIMENSIONS_TOO_SMALL;
    if (require_photo_dimensions &&
        (asset->width < VWS_PHOTO_MIN_WIDTH || asset->height < VWS_PHOTO_MIN_HEIGHT))
        return VWS_ASSET_DIMENSIONS_TOO_SMALL;
    if (asset->width > VWS_IMAGE_MAX_SIDE || asset->height > VWS_IMAGE_MAX_SIDE)
        return VWS_ASSET_DIMENSIONS_TOO_LARGE;
    return VWS_ASSET_OK;
}
vws_asset_error vws_validate_photo_asset(const vws_photo_asset *asset) {
    return validate(asset, VWS_PHOTO_MAX_BYTES, true);
}
vws_asset_error vws_validate_garment_asset(const vws_photo_asset *asset) {
    return validate(asset, VWS_GARMENT_MAX_BYTES, false);
}
